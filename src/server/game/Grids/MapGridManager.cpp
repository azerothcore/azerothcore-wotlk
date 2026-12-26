#include "MapGridManager.h"
#include "GridObjectLoader.h"
#include "GridTerrainLoader.h"
#include "Map.h"

MapGridManager::MapGridManager(Map* map)
    : _map(map), _createdGridsCount(0), _loadedGridsCount(0)
{
    for (uint32 x = 0; x < MAX_NUMBER_OF_GRIDS; ++x)
        for (uint32 y = 0; y < MAX_NUMBER_OF_GRIDS; ++y)
            _mapGrid[x][y].store(nullptr, std::memory_order_relaxed);
}

MapGridManager::~MapGridManager()
{
    for (uint32 x = 0; x < MAX_NUMBER_OF_GRIDS; ++x)
    {
        for (uint32 y = 0; y < MAX_NUMBER_OF_GRIDS; ++y)
        {
            MapGridType* grid = _mapGrid[x][y].exchange(nullptr, std::memory_order_acq_rel);
            delete grid;
        }
    }
}

void MapGridManager::CreateGrid(uint16 const x, uint16 const y)
{
    if (!IsValidGridCoordinates(x, y))
        return;

    // Lock-free fast path: terrain/height queries hit this constantly for already-created grids
    if (_mapGrid[x][y].load(std::memory_order_acquire) != nullptr)
        return;

    std::lock_guard<std::mutex> guard(_gridLock);
    if (_mapGrid[x][y].load(std::memory_order_relaxed) != nullptr)
        return;

    // If we are an instance, ensure parent map has already created the grid before proceeding.
    // Note: grid loading is locked and is safe across multiple map threads in the
    // event of multiple child maps attempting to create the same parent map grid
    if (_map->GetInstanceId() != 0)
    {
        Map* parentMap = const_cast<Map*>(_map->GetParent());
        parentMap->EnsureGridCreated(GridCoord(x, y));
    }

    std::unique_ptr<MapGridType> grid = std::make_unique<MapGridType>(x, y);
    grid->link(_map);

    // Terrain is loading during create (should/can we move this to LoadGrid?)
    GridTerrainLoader loader(*grid, _map);
    loader.LoadTerrain();

    _mapGrid[x][y].store(grid.release(), std::memory_order_release);

    _createdGridsCount.fetch_add(1, std::memory_order_relaxed);
}

// Loads objects, terrain already loaded in CreateGrid
bool MapGridManager::LoadGrid(uint16 const x, uint16 const y)
{
    MapGridType* grid = GetGrid(x, y);
    if (!grid || grid->IsObjectDataLoaded())
        return false;

    // Must mark as loaded first, as GridObjectLoader spawning objects can attempt to recursively load the grid
    grid->SetObjectDataLoaded();

    GridObjectLoader loader(*grid, _map);
    loader.LoadAllCellsInGrid();

    _loadedGridsCount.fetch_add(1, std::memory_order_relaxed);
    return true;
}

void MapGridManager::UnloadGrid(uint16 const x, uint16 const y)
{
    MapGridType* grid = GetGrid(x, y);
    if (!grid)
        return;

    {
        GridObjectCleaner worker;
        TypeContainerVisitor<GridObjectCleaner, GridTypeMapContainer> visitor(worker);
        grid->VisitAllCells(visitor);
    }

    _map->RemoveAllObjectsInRemoveList();

    {
        GridObjectUnloader worker;
        TypeContainerVisitor<GridObjectUnloader, GridTypeMapContainer> visitor(worker);
        grid->VisitAllCells(visitor);
    }

    MapGridType* removed = nullptr;
    {
        std::lock_guard<std::mutex> guard(_gridLock);
        removed = _mapGrid[x][y].exchange(nullptr, std::memory_order_acq_rel);
        if (removed)
        {
            if (removed->IsObjectDataLoaded())
                _loadedGridsCount.fetch_sub(1, std::memory_order_relaxed);

            _createdGridsCount.fetch_sub(1, std::memory_order_relaxed);
        }
    }

    delete removed;
}

bool MapGridManager::IsGridCreated(uint16 const x, uint16 const y) const
{
    if (!MapGridManager::IsValidGridCoordinates(x, y))
        return false;

    return _mapGrid[x][y].load(std::memory_order_acquire) != nullptr;
}

bool MapGridManager::IsGridLoaded(uint16 const x, uint16 const y) const
{
    if (!MapGridManager::IsValidGridCoordinates(x, y))
        return false;

    MapGridType* grid = _mapGrid[x][y].load(std::memory_order_acquire);
    return grid && grid->IsObjectDataLoaded();
}

MapGridType* MapGridManager::GetGrid(uint16 const x, uint16 const y) const
{
    if (!MapGridManager::IsValidGridCoordinates(x, y))
        return nullptr;

    return _mapGrid[x][y].load(std::memory_order_acquire);
}

uint32 MapGridManager::GetCreatedGridsCount() const
{
    return _createdGridsCount.load(std::memory_order_relaxed);
}

uint32 MapGridManager::GetLoadedGridsCount() const
{
    return _loadedGridsCount.load(std::memory_order_relaxed);
}

uint32 MapGridManager::GetCreatedCellsInGridCount(uint16 const x, uint16 const y) const
{
    MapGridType* grid = GetGrid(x, y);
    if (grid)
        return grid->GetCreatedCellsCount();

    return 0;
}

uint32 MapGridManager::GetCreatedCellsInMapCount() const
{
    uint32 count = 0;
    for (uint32 gridX = 0; gridX < MAX_NUMBER_OF_GRIDS; ++gridX)
    {
        for (uint32 gridY = 0; gridY < MAX_NUMBER_OF_GRIDS; ++gridY)
        {
            if (MapGridType* grid = GetGrid(gridX, gridY))
                count += grid->GetCreatedCellsCount();
        }
    }
    return count;
}

bool MapGridManager::IsGridsFullyCreated() const
{
    return _createdGridsCount.load(std::memory_order_relaxed) == (MAX_NUMBER_OF_GRIDS * MAX_NUMBER_OF_GRIDS);
}

bool MapGridManager::IsGridsFullyLoaded() const
{
    return _loadedGridsCount.load(std::memory_order_relaxed) == (MAX_NUMBER_OF_GRIDS * MAX_NUMBER_OF_GRIDS);
}

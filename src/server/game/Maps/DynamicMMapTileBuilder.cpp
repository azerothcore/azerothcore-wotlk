/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "DynamicMMapTileBuilder.h"
#include "DetourNavMesh.h"
#include "DisableMgr.h"
#include "DynamicTree.h"
#include "GameObjectModel.h"
#include "MMapMgr.h"
#include "Map.h"
#include "MapCollisionData.h"
#include "MapDefines.h"
#include "TerrainBuilder.h"
#include "TileBuilder.h"
#include "World.h"
#include "WorldModel.h"
#include <G3D/Array.h>
#include <G3D/Matrix3.h>
#include <G3D/Vector3.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <compare>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

namespace MMAP
{
    struct AsyncTileResult
    {
        TileResult Result;
        std::atomic<bool> IsReady{false};
    };
}

namespace
{
    constexpr std::size_t MAX_TILE_CACHE_ENTRIES = 128;

    uint32 FloatBits(float value) noexcept
    {
        if (value == 0.0f)
            value = 0.0f;

        return std::bit_cast<uint32>(value);
    }

    struct TileCacheKeyObject
    {
        std::string ModelName;
        uint32 ScaleBits{0};
        std::array<uint32, 3> PositionBits{};
        std::array<uint32, 9> InvRotBits{};
        bool IsM2{false};

        bool operator==(TileCacheKeyObject const&) const = default;
        auto operator<=>(TileCacheKeyObject const&) const = default;
    };

    struct TileCacheKey
    {
        uint32 MapId{0};
        uint32 GridX{0};
        uint32 GridY{0};
        std::size_t Hash{0};
        std::vector<TileCacheKeyObject> Objects;

        bool operator==(TileCacheKey const& other) const
        {
            return Hash == other.Hash && MapId == other.MapId &&
                   GridX == other.GridX && GridY == other.GridY &&
                   Objects == other.Objects;
        }
    };

    struct TileCacheKeyHash
    {
        std::size_t operator()(TileCacheKey const& key) const noexcept
        {
            return key.Hash;
        }
    };

    void HashCombine(uint64& seed, uint64 value) noexcept
    {
        seed ^= value;
        seed *= 1099511628211ull;
    }

    std::size_t ComputeKeyHash(TileCacheKey const& key) noexcept
    {
        uint64 h = 14695981039346656037ull;
        HashCombine(h, key.MapId);
        HashCombine(h, key.GridX);
        HashCombine(h, key.GridY);
        for (TileCacheKeyObject const& obj : key.Objects)
        {
            for (unsigned char ch : obj.ModelName)
                HashCombine(h, ch);

            HashCombine(h, 0xffu);
            HashCombine(h, obj.ScaleBits);
            for (uint32 coord : obj.PositionBits)
                HashCombine(h, coord);

            for (uint32 elem : obj.InvRotBits)
                HashCombine(h, elem);

            HashCombine(h, obj.IsM2 ? 1u : 0u);
        }

        return static_cast<std::size_t>(h);
    }

    struct ModelSnapshot
    {
        std::shared_ptr<VMAP::WorldModel const> WorldModel;
        G3D::Vector3 Position;
        G3D::Matrix3 InvRot;
        float Scale{1.0f};
        bool IsM2{false};
    };

    struct TileWorkItem
    {
        TileCacheKey Key;
        std::string DataPath;
        dtNavMeshParams NavMeshParams{};
        std::vector<ModelSnapshot> Models;
        std::shared_ptr<MMAP::AsyncTileResult> Result;
    };

    MMAP::TileResult BuildTileOnWorker(MMAP::TileBuilder& tileBuilder, TileWorkItem const& item)
    {
        uint32 const mapId = item.Key.MapId;
        uint32 const gridX = item.Key.GridX;
        uint32 const gridY = item.Key.GridY;
        uint32 const tileX = gridY;
        uint32 const tileY = gridX;

        MmapTileHeader tileHeader{};
        if (!MMAP::MMapMgr::ReadTileHeader(mapId, static_cast<int32>(gridX), static_cast<int32>(gridY),
                                           tileHeader, item.DataPath))
            return {};

        MMAP::TerrainBuilder terrainBuilder(item.DataPath, tileHeader.usesLiquids == 0);
        MMAP::MeshData meshData;

        terrainBuilder.loadMap(mapId, tileX, tileY, meshData);
        terrainBuilder.loadVMap(mapId, gridX, gridY, meshData);

        G3D::Matrix3 const mirrorXY(-1.0f, 0.0f, 0.0f,
                                     0.0f, -1.0f, 0.0f,
                                     0.0f, 0.0f, 1.0f);
        for (ModelSnapshot const& model : item.Models)
        {
            G3D::Vector3 const position(-model.Position.x, -model.Position.y, model.Position.z);
            G3D::Matrix3 const rotation = model.InvRot * mirrorXY;
            MMAP::TerrainBuilder::loadVMapModel(*model.WorldModel, position, rotation,
                                                model.Scale, model.IsM2, meshData);
        }

        if (!meshData.solidVerts.size() && !meshData.liquidVerts.size())
            return {};

        MMAP::TerrainBuilder::cleanVertices(meshData.solidVerts, meshData.solidTris);
        MMAP::TerrainBuilder::cleanVertices(meshData.liquidVerts, meshData.liquidTris);

        G3D::Array<float> allVerts;
        allVerts.append(meshData.liquidVerts);
        allVerts.append(meshData.solidVerts);
        if (!allVerts.size())
            return {};

        float bmin[3];
        float bmax[3];
        MMAP::TileBuilder::GetTileBounds(tileX, tileY, allVerts.getCArray(), allVerts.size() / 3, bmin, bmax);

        return tileBuilder.BuildMoveMapTile(mapId, tileX, tileY, meshData, bmin, bmax,
                                            tileHeader.recastConfig, &item.NavMeshParams);
    }

    class TileWorkerCache
    {
    public:
        static TileWorkerCache& Instance()
        {
            static TileWorkerCache instance;
            return instance;
        }

        ~TileWorkerCache()
        {
            Shutdown();
        }

        std::shared_ptr<MMAP::AsyncTileResult> RequestBuild(TileWorkItem&& item)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (_stopping)
            {
                auto cancelled = std::make_shared<MMAP::AsyncTileResult>();
                cancelled->IsReady.store(true, std::memory_order_release);
                return cancelled;
            }

            if (auto it = _cache.find(item.Key); it != _cache.end())
                return it->second;

            if (_cache.size() >= MAX_TILE_CACHE_ENTRIES)
                _cache.clear();

            auto result = std::make_shared<MMAP::AsyncTileResult>();
            item.Result = result;
            _cache.emplace(item.Key, result);

            if (!_worker.joinable())
                _worker = std::thread([this] { WorkerLoop(); });

            _queue.push_back(std::move(item));
            _cv.notify_one();
            return result;
        }

        void Shutdown()
        {
            std::thread workerToJoin;
            std::deque<TileWorkItem> dropped;
            {
                std::lock_guard<std::mutex> lock(_mutex);
                _stopping = true;
                dropped.swap(_queue);
                workerToJoin.swap(_worker);
                _cache.clear();
                _cv.notify_all();
            }

            for (TileWorkItem& item : dropped)
                if (item.Result)
                    item.Result->IsReady.store(true, std::memory_order_release);

            if (workerToJoin.joinable())
                workerToJoin.join();

            std::lock_guard<std::mutex> lock(_mutex);
            _stopping = false;
        }

    private:
        void WorkerLoop()
        {
            MMAP::TileBuilder tileBuilder;
            while (true)
            {
                TileWorkItem item;
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    _cv.wait(lock, [this] { return _stopping || !_queue.empty(); });
                    if (_stopping)
                        break;

                    item = std::move(_queue.front());
                    _queue.pop_front();
                }

                MMAP::TileResult built = BuildTileOnWorker(tileBuilder, item);
                bool const ok = built.data && built.size > 0;
                item.Result->Result = std::move(built);

                if (!ok)
                {
                    std::lock_guard<std::mutex> lock(_mutex);
                    if (auto it = _cache.find(item.Key); it != _cache.end() && it->second == item.Result)
                        _cache.erase(it);
                }

                item.Result->IsReady.store(true, std::memory_order_release);
            }
        }

        std::mutex _mutex;
        std::condition_variable _cv;
        std::deque<TileWorkItem> _queue;
        std::unordered_map<TileCacheKey, std::shared_ptr<MMAP::AsyncTileResult>, TileCacheKeyHash> _cache;
        std::thread _worker;
        bool _stopping{false};
    };
}

namespace MMAP
{
    DynamicTileBuilder::DynamicTileBuilder(Map* map) : _map(map)
    {
    }

    DynamicTileBuilder::~DynamicTileBuilder() = default;

    void DynamicTileBuilder::AddTile(uint32 gridX, uint32 gridY)
    {
        if (gridX >= MAX_NUMBER_OF_GRIDS || gridY >= MAX_NUMBER_OF_GRIDS)
            return;

        TileCoord const coord{ gridX, gridY };
        if (std::find(_tilesToRebuild.begin(), _tilesToRebuild.end(), coord) != _tilesToRebuild.end())
            return;

        _tilesToRebuild.push_back(coord);
    }

    void DynamicTileBuilder::Update()
    {
        if (!DisableMgr::IsPathfindingEnabled(_map))
        {
            _tilesToRebuild.clear();
            _pendingSwaps.clear();
            return;
        }

        if (!_tilesToRebuild.empty())
        {
            std::vector<TileCoord> queued;
            queued.swap(_tilesToRebuild);

            for (TileCoord const& coord : queued)
                QueueTileBuild(coord.GridX, coord.GridY);
        }

        if (_pendingSwaps.empty())
            return;

        for (auto it = _pendingSwaps.begin(); it != _pendingSwaps.end();)
        {
            AsyncTileResult const* result = it->second.get();
            if (!result || !result->IsReady.load(std::memory_order_acquire))
            {
                ++it;
                continue;
            }

            if (result->Result.data && result->Result.size > 0)
                _map->GetMapCollisionData().SwapMMapTile(result->Result.data.get(), result->Result.size);

            it = _pendingSwaps.erase(it);
        }
    }

    void DynamicTileBuilder::QueueTileBuild(uint32 gridX, uint32 gridY)
    {
        dtNavMesh const* navMesh = _map->GetMapCollisionData().GetMMapData().GetNavMesh();
        if (!navMesh)
            return;

        dtNavMeshParams const* navParams = navMesh->getParams();
        if (!navParams)
            return;

        uint32 const tileX = gridY;
        uint32 const tileY = gridX;
        float bmin[3];
        float bmax[3];
        TileBuilder::GetTileBounds(tileX, tileY, nullptr, 0, bmin, bmax);

        float const midPos[3] = {
            (bmin[0] + bmax[0]) * 0.5f,
            0.0f,
            (bmin[2] + bmax[2]) * 0.5f
        };
        int dtTileX = 0;
        int dtTileY = 0;
        navMesh->calcTileLoc(midPos, &dtTileX, &dtTileY);

        if (!navMesh->getTileRefAt(dtTileX, dtTileY, 0))
            return;

        TileWorkItem item;
        item.Key.MapId = _map->GetId();
        item.Key.GridX = gridX;
        item.Key.GridY = gridY;
        item.DataPath = sWorld->GetDataPath();
        item.NavMeshParams = *navParams;

        std::vector<GameObjectModel const*> const models =
            _map->GetMapCollisionData().GetDynamicTree().GetModelsInTile(gridX, gridY);
        for (GameObjectModel const* model : models)
        {
            if (!model || !model->IsIncludedInNavMesh() || !model->isEnabled())
                continue;

            std::shared_ptr<VMAP::WorldModel const> worldModel = model->GetWorldModel();
            if (!worldModel)
                continue;

            ModelSnapshot snap;
            snap.WorldModel = std::move(worldModel);
            snap.Position = model->GetPosition();
            snap.InvRot = model->GetInvRot();
            snap.Scale = model->GetScale();
            snap.IsM2 = !model->IsMapObject();

            TileCacheKeyObject keyObj;
            keyObj.ModelName = model->name;
            keyObj.ScaleBits = FloatBits(snap.Scale);
            keyObj.PositionBits = {
                FloatBits(snap.Position.x),
                FloatBits(snap.Position.y),
                FloatBits(snap.Position.z)
            };
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 3; ++c)
                    keyObj.InvRotBits[static_cast<std::size_t>(r * 3 + c)] = FloatBits(snap.InvRot[r][c]);

            keyObj.IsM2 = snap.IsM2;
            item.Models.push_back(std::move(snap));
            item.Key.Objects.push_back(std::move(keyObj));
        }

        std::sort(item.Key.Objects.begin(), item.Key.Objects.end());
        item.Key.Hash = ComputeKeyHash(item.Key);

        std::shared_ptr<AsyncTileResult> pending = TileWorkerCache::Instance().RequestBuild(std::move(item));
        uint32 const packedTile = (gridX << 16) | gridY;
        for (auto& [key, existing] : _pendingSwaps)
        {
            if (key == packedTile)
            {
                existing = std::move(pending);
                return;
            }
        }

        _pendingSwaps.emplace_back(packedTile, std::move(pending));
    }

    void DynamicTileBuilder::Shutdown()
    {
        TileWorkerCache::Instance().Shutdown();
    }
}

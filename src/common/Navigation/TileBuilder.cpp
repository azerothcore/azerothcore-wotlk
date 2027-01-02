/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "TileBuilder.h"
#include "DetourAlloc.h"
#include "DetourNavMeshBuilder.h"
#include "Log.h"
#include <algorithm>
#include <cfloat>
#include <cstring>
#include <memory>

namespace
{
    struct SubTile
    {
        SubTile() = default;
        ~SubTile()
        {
            rcFreeCompactHeightfield(chf);
            rcFreeContourSet(cset);
            rcFreeHeightField(solid);
            rcFreePolyMesh(pmesh);
            rcFreePolyMeshDetail(dmesh);
        }

        rcCompactHeightfield* chf{nullptr};
        rcHeightfield* solid{nullptr};
        rcContourSet* cset{nullptr};
        rcPolyMesh* pmesh{nullptr};
        rcPolyMeshDetail* dmesh{nullptr};
    };

    struct PolyMeshDeleter
    {
        void operator()(rcPolyMesh* mesh) const noexcept { rcFreePolyMesh(mesh); }
    };

    struct PolyMeshDetailDeleter
    {
        void operator()(rcPolyMeshDetail* mesh) const noexcept { rcFreePolyMeshDetail(mesh); }
    };
}

namespace MMAP
{
    void DetourDataDeleter::operator()(unsigned char* data) const noexcept
    {
        dtFree(data);
    }

    TileResult TileBuilder::BuildMoveMapTile(uint32 mapID,
                                             uint32 tileX,
                                             uint32 tileY,
                                             MeshData& meshData,
                                             float bmin[3],
                                             float bmax[3],
                                             MmapTileRecastConfig const& cfg,
                                             dtNavMeshParams const* navMeshParams,
                                             rcPolyMesh** outPolyMesh,
                                             rcPolyMeshDetail** outPolyMeshDetail)
    {
        TileResult tileResult;
        if (!navMeshParams)
            return tileResult;

        float* tVerts = meshData.solidVerts.getCArray();
        int tVertCount = meshData.solidVerts.size() / 3;
        int* tTris = meshData.solidTris.getCArray();
        int tTriCount = meshData.solidTris.size() / 3;

        float* lVerts = meshData.liquidVerts.getCArray();
        int lVertCount = meshData.liquidVerts.size() / 3;
        int* lTris = meshData.liquidTris.getCArray();
        int lTriCount = meshData.liquidTris.size() / 3;
        uint8* lTriFlags = meshData.liquidType.getCArray();

        int const tilesPerMap = static_cast<int>(cfg.tilesPerMapEdge);
        float const baseUnitDim = cfg.baseUnitDim;

        rcConfig config = GetRecastConfig(cfg, bmin, bmax);

        // this sets the dimensions of the heightfield - should maybe happen before border padding
        rcCalcGridSize(config.bmin, config.bmax, config.cs, &config.width, &config.height);

        // allocate subregions : tiles
        std::unique_ptr<SubTile[]> tiles = std::make_unique<SubTile[]>(tilesPerMap * tilesPerMap);

        // Initialize per tile config.
        rcConfig tileCfg = config;
        tileCfg.width = config.tileSize + config.borderSize * 2;
        tileCfg.height = config.tileSize + config.borderSize * 2;

        // merge per tile poly and detail meshes
        std::unique_ptr<rcPolyMesh*[]> pmmerge = std::make_unique<rcPolyMesh*[]>(tilesPerMap * tilesPerMap);
        std::unique_ptr<rcPolyMeshDetail*[]> dmmerge = std::make_unique<rcPolyMeshDetail*[]>(tilesPerMap * tilesPerMap);
        int nmerge = 0;

        // build all tiles
        for (int y = 0; y < tilesPerMap; ++y)
        {
            for (int x = 0; x < tilesPerMap; ++x)
            {
                SubTile& tile = tiles[x + y * tilesPerMap];

                // Calculate the per tile bounding box.
                tileCfg.bmin[0] = config.bmin[0] + x * float(config.tileSize * config.cs);
                tileCfg.bmin[2] = config.bmin[2] + y * float(config.tileSize * config.cs);
                tileCfg.bmax[0] = config.bmin[0] + (x + 1) * float(config.tileSize * config.cs);
                tileCfg.bmax[2] = config.bmin[2] + (y + 1) * float(config.tileSize * config.cs);

                tileCfg.bmin[0] -= tileCfg.borderSize * tileCfg.cs;
                tileCfg.bmin[2] -= tileCfg.borderSize * tileCfg.cs;
                tileCfg.bmax[0] += tileCfg.borderSize * tileCfg.cs;
                tileCfg.bmax[2] += tileCfg.borderSize * tileCfg.cs;

                // build heightfield
                tile.solid = rcAllocHeightfield();
                if (!tile.solid || !rcCreateHeightfield(&_rcContext, *tile.solid, tileCfg.width, tileCfg.height, tileCfg.bmin, tileCfg.bmax, tileCfg.cs, tileCfg.ch))
                {
                    LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: Failed building heightfield!",
                              mapID, tileX, tileY);
                    continue;
                }

                // mark all walkable tiles, both liquids and solids
                if (tTriCount > 0)
                {
                    std::unique_ptr<unsigned char[]> triFlags = std::make_unique<unsigned char[]>(tTriCount);
                    std::memset(triFlags.get(), NAV_GROUND, tTriCount * sizeof(unsigned char));
                    rcClearUnwalkableTriangles(&_rcContext, tileCfg.walkableSlopeAngle, tVerts, tVertCount, tTris, tTriCount, triFlags.get());
                    rcRasterizeTriangles(&_rcContext, tVerts, tVertCount, tTris, triFlags.get(), tTriCount, *tile.solid, config.walkableClimb);
                }

                rcFilterLowHangingWalkableObstacles(&_rcContext, config.walkableClimb, *tile.solid);
                rcFilterLedgeSpans(&_rcContext, tileCfg.walkableHeight, tileCfg.walkableClimb, *tile.solid);
                rcFilterWalkableLowHeightSpans(&_rcContext, tileCfg.walkableHeight, *tile.solid);

                // add liquid triangles
                if (lTriCount > 0)
                    rcRasterizeTriangles(&_rcContext, lVerts, lVertCount, lTris, lTriFlags, lTriCount, *tile.solid, config.walkableClimb);

                // compact heightfield spans
                tile.chf = rcAllocCompactHeightfield();
                if (!tile.chf || !rcBuildCompactHeightfield(&_rcContext, tileCfg.walkableHeight, tileCfg.walkableClimb, *tile.solid, *tile.chf))
                {
                    LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: Failed compacting heightfield!",
                              mapID, tileX, tileY);
                    continue;
                }

                // build polymesh intermediates
                if (!rcErodeWalkableArea(&_rcContext, config.walkableRadius, *tile.chf))
                {
                    LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: Failed eroding area!",
                              mapID, tileX, tileY);
                    continue;
                }

                if (!rcBuildDistanceField(&_rcContext, *tile.chf))
                {
                    LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: Failed building distance field!",
                              mapID, tileX, tileY);
                    continue;
                }

                if (!rcBuildRegions(&_rcContext, *tile.chf, tileCfg.borderSize, tileCfg.minRegionArea, tileCfg.mergeRegionArea))
                {
                    LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: Failed building regions!",
                              mapID, tileX, tileY);
                    continue;
                }

                tile.cset = rcAllocContourSet();
                if (!tile.cset || !rcBuildContours(&_rcContext, *tile.chf, tileCfg.maxSimplificationError, tileCfg.maxEdgeLen, *tile.cset))
                {
                    LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: Failed building contours!",
                              mapID, tileX, tileY);
                    continue;
                }

                // build polymesh
                tile.pmesh = rcAllocPolyMesh();
                if (!tile.pmesh || !rcBuildPolyMesh(&_rcContext, *tile.cset, tileCfg.maxVertsPerPoly, *tile.pmesh))
                {
                    LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: Failed building polymesh!",
                              mapID, tileX, tileY);
                    continue;
                }

                tile.dmesh = rcAllocPolyMeshDetail();
                if (!tile.dmesh || !rcBuildPolyMeshDetail(&_rcContext, *tile.pmesh, *tile.chf, tileCfg.detailSampleDist, tileCfg.detailSampleMaxError, *tile.dmesh))
                {
                    LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: Failed building polymesh detail!",
                              mapID, tileX, tileY);
                    continue;
                }

                // free those up
                rcFreeHeightField(tile.solid);
                tile.solid = nullptr;
                rcFreeCompactHeightfield(tile.chf);
                tile.chf = nullptr;
                rcFreeContourSet(tile.cset);
                tile.cset = nullptr;

                pmmerge[nmerge] = tile.pmesh;
                dmmerge[nmerge] = tile.dmesh;
                nmerge++;
            }
        }

        std::unique_ptr<rcPolyMesh, PolyMeshDeleter> polyMesh(rcAllocPolyMesh());
        if (!polyMesh)
        {
            LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: alloc polyMesh FAILED!", mapID, tileX, tileY);
            return tileResult;
        }

        rcMergePolyMeshes(&_rcContext, pmmerge.get(), nmerge, *polyMesh);

        std::unique_ptr<rcPolyMeshDetail, PolyMeshDetailDeleter> polyMeshDetail(rcAllocPolyMeshDetail());
        if (!polyMeshDetail)
        {
            LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: alloc polyMeshDetail FAILED!", mapID, tileX, tileY);
            return tileResult;
        }

        rcMergePolyMeshDetails(&_rcContext, dmmerge.get(), nmerge, *polyMeshDetail);

        // free things up
        pmmerge.reset();
        dmmerge.reset();
        tiles.reset();

        // set polygons as walkable
        for (int i = 0; i < polyMesh->npolys; ++i)
            if (polyMesh->areas[i] & RC_WALKABLE_AREA)
                polyMesh->flags[i] = polyMesh->areas[i];

        // setup mesh parameters
        dtNavMeshCreateParams params;
        std::memset(&params, 0, sizeof(params));
        params.verts = polyMesh->verts;
        params.vertCount = polyMesh->nverts;
        params.polys = polyMesh->polys;
        params.polyAreas = polyMesh->areas;
        params.polyFlags = polyMesh->flags;
        params.polyCount = polyMesh->npolys;
        params.nvp = polyMesh->nvp;
        params.detailMeshes = polyMeshDetail->meshes;
        params.detailVerts = polyMeshDetail->verts;
        params.detailVertsCount = polyMeshDetail->nverts;
        params.detailTris = polyMeshDetail->tris;
        params.detailTriCount = polyMeshDetail->ntris;

        params.offMeshConVerts = meshData.offMeshConnections.getCArray();
        params.offMeshConCount = meshData.offMeshConnections.size() / 6;
        params.offMeshConRad = meshData.offMeshConnectionRads.getCArray();
        params.offMeshConDir = meshData.offMeshConnectionDirs.getCArray();
        params.offMeshConAreas = meshData.offMeshConnectionsAreas.getCArray();
        params.offMeshConFlags = meshData.offMeshConnectionsFlags.getCArray();

        params.walkableHeight = baseUnitDim * config.walkableHeight;  // agent height
        params.walkableRadius = baseUnitDim * config.walkableRadius;  // agent radius
        params.walkableClimb = baseUnitDim * config.walkableClimb;    // keep less than walkableHeight (aka agent height)!
        params.tileX = (((bmin[0] + bmax[0]) / 2) - navMeshParams->orig[0]) / GRID_SIZE;
        params.tileY = (((bmin[2] + bmax[2]) / 2) - navMeshParams->orig[2]) / GRID_SIZE;
        rcVcopy(params.bmin, bmin);
        rcVcopy(params.bmax, bmax);
        // Flat tiles have zero input Y span while voxelized/detail mesh heights sit above bmin[1];
        // expand bmax[1] so Detour's quantized BV-tree query clamp still overlaps those polygons.
        for (int i = 0; i < polyMesh->nverts; ++i)
            params.bmax[1] = std::max(params.bmax[1], params.bmin[1] + static_cast<float>(polyMesh->verts[i * 3 + 1]) * config.ch);

        for (int i = 0; i < polyMeshDetail->nverts; ++i)
            params.bmax[1] = std::max(params.bmax[1], polyMeshDetail->verts[i * 3 + 1]);
        params.cs = config.cs;
        params.ch = config.ch;
        params.tileLayer = 0;
        params.buildBvTree = true;

        if (outPolyMesh)
            *outPolyMesh = polyMesh.release();

        if (outPolyMeshDetail)
            *outPolyMeshDetail = polyMeshDetail.release();

        // these values are checked within dtCreateNavMeshData - handle them here
        // so we have a clear error message
        if (params.nvp > DT_VERTS_PER_POLYGON)
        {
            LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: Invalid verts-per-polygon value!",
                      mapID, tileX, tileY);
            return tileResult;
        }

        if (params.vertCount >= 0xffff)
        {
            LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: Too many vertices! {} out of {}!",
                      mapID, tileX, tileY, params.vertCount, 0xffff);
            return tileResult;
        }

        if (!params.vertCount || !params.verts)
        {
            // occurs mostly when adjacent tiles have models loaded that do not span into this tile
            LOG_DEBUG("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: No vertices to build tile!", mapID, tileX, tileY);
            return tileResult;
        }

        if (!params.polyCount || !params.polys)
        {
            // flat tiles with no actual geometry
            LOG_DEBUG("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: No polygons to build on tile!", mapID, tileX, tileY);
            return tileResult;
        }

        if (!params.detailMeshes || !params.detailVerts || !params.detailTris)
        {
            LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: No detail mesh to build tile!", mapID, tileX, tileY);
            return tileResult;
        }

        LOG_DEBUG("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: Building navmesh tile...", mapID, tileX, tileY);
        unsigned char* navData = nullptr;
        int navDataSize = 0;
        if (!dtCreateNavMeshData(&params, &navData, &navDataSize))
        {
            LOG_ERROR("maps.mmapgen", "[Map {:03}] [{:02},{:02}]: Failed building navmesh tile!", mapID, tileX, tileY);
            return tileResult;
        }

        tileResult.data.reset(navData);
        tileResult.size = navDataSize;
        return tileResult;
    }

    void TileBuilder::GetTileBounds(uint32 tileX, uint32 tileY, float const* verts, int vertCount, float* bmin, float* bmax)
    {
        // this is for elevation
        if (verts && vertCount)
            rcCalcBounds(verts, vertCount, bmin, bmax);
        else
        {
            bmin[1] = FLT_MIN;
            bmax[1] = FLT_MAX;
        }

        // this is for width and depth
        bmax[0] = (32 - int(tileX)) * GRID_SIZE;
        bmax[2] = (32 - int(tileY)) * GRID_SIZE;
        bmin[0] = bmax[0] - GRID_SIZE;
        bmin[2] = bmax[2] - GRID_SIZE;
    }

    rcConfig TileBuilder::GetRecastConfig(MmapTileRecastConfig const& cfg, float const bmin[3], float const bmax[3])
    {
        rcConfig config;
        std::memset(&config, 0, sizeof(rcConfig));

        rcVcopy(config.bmin, bmin);
        rcVcopy(config.bmax, bmax);

        config.maxVertsPerPoly = DT_VERTS_PER_POLYGON;
        config.cs = cfg.cellSizeHorizontal;
        config.ch = cfg.cellSizeVertical;
        config.walkableSlopeAngle = cfg.walkableSlopeAngle;
        config.tileSize = cfg.vertexPerTileEdge;
        config.walkableRadius = cfg.walkableRadius;
        config.borderSize = cfg.walkableRadius + 3;
        config.maxEdgeLen = cfg.vertexPerTileEdge + 1;              // anything bigger than tileSize
        config.walkableHeight = cfg.walkableHeight;
        config.walkableClimb = cfg.walkableClimb;
        config.minRegionArea = rcSqr(60);
        config.mergeRegionArea = rcSqr(50);
        config.maxSimplificationError = cfg.maxSimplificationError; // eliminates most jagged edges (tiny polygons)
        config.detailSampleDist = config.cs * 16;
        config.detailSampleMaxError = config.ch * 1;
        return config;
    }
}

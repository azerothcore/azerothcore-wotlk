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

#ifndef _GAMEOBJECT_MODEL_H
#define _GAMEOBJECT_MODEL_H

#include "Define.h"
#include <G3D/AABox.h>
#include <G3D/Matrix3.h>
#include <G3D/Quat.h>
#include <G3D/Ray.h>
#include <G3D/Vector3.h>
#include <memory>
#include <string>

namespace VMAP
{
    class WorldModel;
    struct AreaInfo;
    struct LocationInfo;
    enum class ModelIgnoreFlags : uint32;
}

class GameObject;
struct GameObjectDisplayInfoEntry;

class GameObjectModelOwnerBase
{
public:
    virtual ~GameObjectModelOwnerBase() = default;

    [[nodiscard]] virtual bool IsSpawned() const = 0;
    [[nodiscard]] virtual bool IsTransport() const { return false; }
    [[nodiscard]] virtual uint32 GetDisplayId() const = 0;
    [[nodiscard]] virtual uint32 GetPhaseMask() const = 0;
    [[nodiscard]] virtual G3D::Vector3 GetPosition() const = 0;
    [[nodiscard]] virtual float GetOrientation() const = 0;
    [[nodiscard]] virtual G3D::Quat GetRotation() const;
    [[nodiscard]] virtual float GetScale() const = 0;
    virtual void DebugVisualizeCorner(G3D::Vector3 const& /*corner*/) const = 0;
};

class GameObjectModel
{
    GameObjectModel()  = default;

public:
    std::string name;

    [[nodiscard]] G3D::AABox const& GetBounds() const { return iBound; }

    ~GameObjectModel() = default;

    [[nodiscard]] G3D::Vector3 const& GetPosition() const { return iPos; }
    [[nodiscard]] G3D::Matrix3 const& GetInvRot() const { return iInvRot; }
    [[nodiscard]] float GetScale() const { return iScale; }
    [[nodiscard]] std::shared_ptr<VMAP::WorldModel const> GetWorldModel() const { return iModel; }

    /** Enables\disables collision. */
    void disable() { phasemask = 0; }
    void enable(uint32 ph_mask) { phasemask = ph_mask; }

    [[nodiscard]] bool isEnabled() const { return phasemask != 0; }
    [[nodiscard]] bool IsMapObject() const { return isWmo; }
    void IncludeInNavMesh(bool enable) { _includeInNavMesh = enable; }
    [[nodiscard]] bool IsIncludedInNavMesh() const { return _includeInNavMesh; }

    bool intersectRay(G3D::Ray const& Ray, float& MaxDist, bool StopAtFirstHit, uint32 ph_mask, VMAP::ModelIgnoreFlags ignoreFlags) const;
    bool GetLocationInfo(G3D::Vector3 const& point, VMAP::LocationInfo& info, uint32 ph_mask) const;
    bool GetLiquidLevel(G3D::Vector3 const& point, VMAP::LocationInfo& info, float& liqHeight) const;

    static GameObjectModel* Create(std::unique_ptr<GameObjectModelOwnerBase> modelOwner, std::string const& dataPath);

    bool UpdatePosition();

private:
    bool initialize(std::unique_ptr<GameObjectModelOwnerBase> modelOwner, std::string const& dataPath);

    uint32 phasemask{0};
    G3D::AABox iBound;
    G3D::Matrix3 iInvRot;
    G3D::Vector3 iPos;
    float iInvScale{0};
    float iScale{0};
    std::shared_ptr<VMAP::WorldModel> iModel;
    std::unique_ptr<GameObjectModelOwnerBase> owner;
    bool isWmo{false};
    bool _includeInNavMesh{false};
};

void LoadGameObjectModelList(std::string const& dataPath);

#endif // _GAMEOBJECT_MODEL_H

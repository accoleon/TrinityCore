/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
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

#include "ModelInstance.h"
#include "WorldModel.h"
#include "MapTree.h"

using G3D::Vector3;
using G3D::Ray;

namespace
{
    /// How far behind the end of a ray its entry into a box still counts, for rounding.
    constexpr float ENTRY_MARGIN_YD = 0.01f;

    /// Whether \a ray starts in \a box or enters it before \a maxDist: the test of `G3D::Ray::intersectionTime` without the distance.
    bool EntersBox(Ray const& ray, G3D::AABox const& box, float maxDist)
    {
        Vector3 const& origin = ray.origin();
        Vector3 const& direction = ray.direction();
        Vector3 const& low = box.low();
        Vector3 const& high = box.high();
        float reach[3] = { -1.0f, -1.0f, -1.0f };
        bool inside = true;
        for (int axis = 0; axis < 3; ++axis)
        {
            if (origin[axis] >= low[axis] && origin[axis] <= high[axis])
                continue;

            inside = false;
            float const side = origin[axis] < low[axis] ? low[axis] : high[axis];
            // The ray leads away from this side: it meets the box nowhere.
            if (!((side - origin[axis]) * direction[axis] > 0.0f))
                return false;
            reach[axis] = (side - origin[axis]) / direction[axis];
        }

        if (inside)
            return true;

        int last = reach[1] > reach[0] ? 1 : 0;
        if (reach[2] > reach[last])
            last = 2;
        if (reach[last] > maxDist + ENTRY_MARGIN_YD)
            return false;
        for (int axis = 0; axis < 3; ++axis)
        {
            if (axis == last)
                continue;
            float const at = origin[axis] + reach[last] * direction[axis];
            if (at < low[axis] || at > high[axis])
                return false;
        }
        return true;
    }
}

namespace VMAP
{
    ModelInstance::ModelInstance(ModelSpawn const& spawn, std::shared_ptr<WorldModel> model) : ModelMinimalData(spawn), iModel(std::move(model)), referencingTiles(0)
    {
        iInvRot = G3D::Matrix3::fromEulerAnglesZYX(G3D::pif() * spawn.iRot.y / 180.f, G3D::pif() * spawn.iRot.x / 180.f, G3D::pif() * spawn.iRot.z / 180.f).inverse();
        iInvScale = 1.f / iScale;
    }

    bool ModelInstance::intersectRay(G3D::Ray const& pRay, float& pMaxDist, bool pStopAtFirstHit, ModelIgnoreFlags ignoreFlags) const
    {
        if (!iModel)
        {
            //std::cout << "<object not loaded>\n";
            return false;
        }
        if (!EntersBox(pRay, iBound, pMaxDist))
            return false;

        // child bounds are defined in object space:
        Vector3 p = iInvRot * (pRay.origin() - iPos) * iInvScale;
        Ray modRay(p, iInvRot * pRay.direction());
        float distance = pMaxDist * iInvScale;
        bool hit = iModel->IntersectRay(modRay, distance, pStopAtFirstHit, ignoreFlags);
        if (hit)
        {
            distance *= iScale;
            pMaxDist = distance;
        }
        return hit;
    }

    bool ModelInstance::GetLocationInfo(G3D::Vector3 const& p, LocationInfo& info) const
    {
        if (!iModel)
        {
#ifdef VMAP_DEBUG
            std::cout << "<object not loaded>\n";
#endif
            return false;
        }

        // M2 files don't contain area info, only WMO files
        if (iModel->IsM2())
            return false;
        if (!iBound.contains(p))
            return false;
        // child bounds are defined in object space:
        Vector3 pModel = iInvRot * (p - iPos) * iInvScale;
        Vector3 zDirModel = iInvRot * Vector3(0.f, 0.f, -1.f);

        WorldModelLocationInfoQueryResult locationQueryResult;
        if (iModel->GetLocationInfo(pModel, zDirModel, locationQueryResult))
        {
            Vector3 modelGround = pModel + locationQueryResult.distanceToModel * zDirModel;
            // Transform back to world space. Note that:
            // Mat * vec == vec * Mat.transpose()
            // and for rotation matrices: Mat.inverse() == Mat.transpose()
            float world_Z = ((modelGround * iInvRot) * iScale + iPos).z;
            if (info.ground_Z < world_Z) // hm...could it be handled automatically with zDist at intersection?
            {
                info.rootId = locationQueryResult.rootId;
                info.hitModel = locationQueryResult.hitModel;
                info.ground_Z = world_Z;
                return true;
            }
        }
        return false;
    }

    bool ModelInstance::GetLiquidLevel(G3D::Vector3 const& p, GroupModel const* model, float& liqHeight) const
    {
        // child bounds are defined in object space:
        Vector3 pModel = iInvRot * (p - iPos) * iInvScale;
        //Vector3 zDirModel = iInvRot * Vector3(0.f, 0.f, -1.f);
        float zDist;
        if (model->GetLiquidLevel(pModel, zDist))
        {
            // calculate world height (zDist in model coords):
            liqHeight = (Vector3(pModel.x, pModel.y, zDist) * iInvRot * iScale + iPos).z;
            return true;
        }
        return false;
    }

    // A WMO can hold a room's liquid in a group other than the one holding its floor. Takes the lowest liquid of a group
    // whose bound contains the point and whose liquid tiles cover it, when that surface lies above the floor under the
    // point. A ledge or overhang over the point does not cut it off: the liquid fills the space under it.
    GroupModel const* ModelInstance::FindLiquidGroup(G3D::Vector3 const& p, float groundZ, float& liqHeight) const
    {
        if (!iModel || iModel->IsM2())
            return nullptr;

        Vector3 pModel = iInvRot * (p - iPos) * iInvScale;
        GroupModel const* found = nullptr;
        for (GroupModel const& group : iModel->getGroupModels())
        {
            WmoLiquid const* liquid = group.GetLiquid();
            if (!liquid || !liquid->GetFlagsStorage())
                continue;

            if (!group.GetBound().contains(pModel))
                continue;

            float zModel;
            if (!group.GetLiquidLevel(pModel, zModel))
                continue;

            float level = (Vector3(pModel.x, pModel.y, zModel) * iInvRot * iScale + iPos).z;
            if (level <= groundZ)
                continue;

            if (found && level >= liqHeight)
                continue;

            found = &group;
            liqHeight = level;
        }
        return found;
    }

    bool ModelSpawn::readFromFile(FILE* rf, ModelSpawn& spawn)
    {
        uint32 check = 0, nameLen;
        check += fread(&spawn.flags, sizeof(uint8), 1, rf);
        // EoF?
        if (!check)
        {
            if (ferror(rf))
                std::cout << "Error reading ModelSpawn!\n";
            return false;
        }
        check += fread(&spawn.adtId, sizeof(uint8), 1, rf);
        check += fread(&spawn.ID, sizeof(uint32), 1, rf);
        check += fread(&spawn.iPos, sizeof(float), 3, rf);
        check += fread(&spawn.iRot, sizeof(float), 3, rf);
        check += fread(&spawn.iScale, sizeof(float), 1, rf);
        bool has_bound = (spawn.flags & MOD_HAS_BOUND) != 0;
        if (has_bound) // only WMOs have bound in MPQ, only available after computation
        {
            Vector3 bLow, bHigh;
            check += fread(&bLow, sizeof(float), 3, rf);
            check += fread(&bHigh, sizeof(float), 3, rf);
            spawn.iBound = G3D::AABox(bLow, bHigh);
        }
        check += fread(&nameLen, sizeof(uint32), 1, rf);
        if (check != uint32(has_bound ? 17 : 11))
        {
            std::cout << "Error reading ModelSpawn!\n";
            return false;
        }
        char nameBuff[500];
        if (nameLen > 500) // file names should never be that long, must be file error
        {
            std::cout << "Error reading ModelSpawn, file name too long!\n";
            return false;
        }
        check = fread(nameBuff, sizeof(char), nameLen, rf);
        if (check != nameLen)
        {
            std::cout << "Error reading ModelSpawn!\n";
            return false;
        }
        spawn.name = std::string(nameBuff, nameLen);
        return true;
    }

    bool ModelSpawn::writeToFile(FILE* wf, ModelSpawn const& spawn)
    {
        uint32 check = 0;
        check += fwrite(&spawn.flags, sizeof(uint8), 1, wf);
        check += fwrite(&spawn.adtId, sizeof(uint8), 1, wf);
        check += fwrite(&spawn.ID, sizeof(uint32), 1, wf);
        check += fwrite(&spawn.iPos, sizeof(float), 3, wf);
        check += fwrite(&spawn.iRot, sizeof(float), 3, wf);
        check += fwrite(&spawn.iScale, sizeof(float), 1, wf);
        bool has_bound = (spawn.flags & MOD_HAS_BOUND) != 0;
        if (has_bound) // only WMOs have bound in MPQ, only available after computation
        {
            check += fwrite(&spawn.iBound.low(), sizeof(float), 3, wf);
            check += fwrite(&spawn.iBound.high(), sizeof(float), 3, wf);
        }
        uint32 nameLen = spawn.name.length();
        check += fwrite(&nameLen, sizeof(uint32), 1, wf);
        if (check != uint32(has_bound ? 17 : 11)) return false;
        check = fwrite(spawn.name.c_str(), sizeof(char), nameLen, wf);
        if (check != nameLen) return false;
        return true;
    }

}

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

#ifndef __PLAYER_TAXI_H__
#define __PLAYER_TAXI_H__

#include "DBCStructure.h"
#include "SharedDefines.h"
#include <deque>
#include <iosfwd>
#include <string>
#include <string_view>

class ByteBuffer;

class AC_GAME_API PlayerTaxi
{
public:
    PlayerTaxi() : m_flightMasterFactionId(0) { m_taximask.fill(0); }
    ~PlayerTaxi() = default;

    // Nodes
    void InitTaxiNodesForLevel(uint32 race, uint32 chrClass, uint8 level);
    bool LoadTaxiMask(std::string_view data);

    [[nodiscard]] bool IsTaximaskNodeKnown(uint32 nodeidx) const
    {
        uint32 field   = (nodeidx - 1) / 32;
        uint32 submask = 1 << ((nodeidx - 1) % 32);
        if (field >= TaxiMaskSize) // node 0 wraps around past the mask too
            return false;

        return (m_taximask[field] & submask) == submask;
    }

    bool SetTaximaskNode(uint32 nodeidx)
    {
        uint32 field   = (nodeidx - 1) / 32;
        uint32 submask = 1 << ((nodeidx - 1) % 32);
        if (field >= TaxiMaskSize) // node 0 wraps around past the mask too
            return false;

        if ((m_taximask[field] & submask) != submask)
        {
            m_taximask[field] |= submask;
            return true;
        }
        else
            return false;
    }

    void AppendTaximaskTo(ByteBuffer& data, bool all);
    [[nodiscard]] TaxiMask const& GetTaxiMask() const { return m_taximask; }

    // Destinations
    bool LoadTaxiDestinationsFromString(std::string const& values, TeamId teamId);
    std::string SaveTaxiDestinationsToString();

    void ClearTaxiDestinations() { m_TaxiDestinations.clear(); }
    void AddTaxiDestination(uint32 dest) { m_TaxiDestinations.push_back(dest); }
    [[nodiscard]] uint32 GetTaxiSource() const { return m_TaxiDestinations.empty() ? 0 : m_TaxiDestinations.front(); }
    [[nodiscard]] uint32 GetTaxiDestination() const { return m_TaxiDestinations.size() < 2 ? 0 : m_TaxiDestinations[1]; }
    [[nodiscard]] uint32 GetCurrentTaxiPath() const;
    uint32 NextTaxiDestination()
    {
        if (m_TaxiDestinations.empty())
            return 0;

        m_TaxiDestinations.pop_front();
        return GetTaxiDestination();
    }

    [[nodiscard]] std::deque<uint32> const& GetPath() const { return m_TaxiDestinations; }
    [[nodiscard]] bool empty() const { return m_TaxiDestinations.empty(); }
    [[nodiscard]] FactionTemplateEntry const* GetFlightMasterFactionTemplate() const;
    void SetFlightMasterFactionTemplateId(uint32 factionTemplateId) { m_flightMasterFactionId = factionTemplateId; }

    // Price of one hop after the flight master's discount, as the client shows it: rounded to the nearest copper,
    // half to even, in float
    [[nodiscard]] static uint32 GetDiscountedHopCost(uint32 cost, float discount);

    friend std::ostringstream& operator<< (std::ostringstream& ss, PlayerTaxi const& taxi);

private:
    TaxiMask m_taximask;
    std::deque<uint32> m_TaxiDestinations;
    uint32 m_flightMasterFactionId;
};

#endif

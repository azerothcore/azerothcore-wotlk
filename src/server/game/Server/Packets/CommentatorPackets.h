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

#ifndef CommentatorPackets_h__
#define CommentatorPackets_h__

#include "ObjectGuid.h"
#include "Packet.h"
#include "PacketUtilities.h"
#include <cstddef>
#include <string>
#include <vector>

namespace WorldPackets
{
    namespace Commentator
    {
        // The client keeps 5 players per team in each instance entry and does not bound-check the count.
        constexpr std::size_t MAX_COMMENTATOR_PLAYERS_PER_TEAM = 5;

        // Identifies one arena in the commentator packets; the client only echoes it back.
        // Id is the battleground instance id, Kind its BattlegroundTypeId.
        struct InstanceKey
        {
            uint32 Id = 0;
            uint16 Instance = 0;
            uint8 Kind = 0;
        };

        ByteBuffer& operator<<(ByteBuffer& data, InstanceKey const& key);
        ByteBuffer& operator>>(ByteBuffer& data, InstanceKey& key);

        class CommentatorEnable final : public ClientPacket
        {
        public:
            enum Action : uint32
            {
                ACTION_DISABLE = 0,
                ACTION_ENABLE  = 1,
                ACTION_TOGGLE  = 2
            };

            CommentatorEnable(WorldPacket&& packet) : ClientPacket(CMSG_COMMENTATOR_ENABLE, std::move(packet)) { }

            void Read() override;

            uint32 Action = ACTION_DISABLE;
        };

        class CommentatorGetMapInfo final : public ClientPacket
        {
        public:
            CommentatorGetMapInfo(WorldPacket&& packet) : ClientPacket(CMSG_COMMENTATOR_GET_MAP_INFO, std::move(packet)) { }

            void Read() override;

            // Name of a player whose arena the client should select, or empty (12 characters of up to 4 bytes).
            String<48> PlayerName;
        };

        class CommentatorGetPlayerInfo final : public ClientPacket
        {
        public:
            CommentatorGetPlayerInfo(WorldPacket&& packet) : ClientPacket(CMSG_COMMENTATOR_GET_PLAYER_INFO, std::move(packet)) { }

            void Read() override;

            uint32 MapID = 0;
            InstanceKey Key;
        };

        class CommentatorEnterInstance final : public ClientPacket
        {
        public:
            CommentatorEnterInstance(WorldPacket&& packet) : ClientPacket(CMSG_COMMENTATOR_ENTER_INSTANCE, std::move(packet)) { }

            void Read() override;

            uint32 MapID = 0;
            InstanceKey Key;
            uint64 InstanceGuid = 0;
        };

        class CommentatorExitInstance final : public ClientPacket
        {
        public:
            CommentatorExitInstance(WorldPacket&& packet) : ClientPacket(CMSG_COMMENTATOR_EXIT_INSTANCE, std::move(packet)) { }

            void Read() override { }
        };

        // Switches the client camera in or out of commentator view; the client checks the player flags first.
        class CommentatorStateChanged final : public ServerPacket
        {
        public:
            CommentatorStateChanged() : ServerPacket(SMSG_COMMENTATOR_STATE_CHANGED, 8 + 1) { }

            WorldPacket const* Write() override;

            ObjectGuid Guid;
            bool Enabled = false;
        };

        class CommentatorMapInfo final : public ServerPacket
        {
        public:
            struct Instance
            {
                uint32 MapID = 0;
                InstanceKey Key;
                uint64 InstanceGuid = 0;
                uint32 ElapsedSeconds = 0;
            };

            // One bracket: the client sends these three values back in the slots CommentatorStartInstance fills with
            // team size, minimum level and maximum level.
            struct Bracket
            {
                uint32 TeamSize = 0;
                uint32 MinLevel = 0;
                uint32 MaxLevel = 0;
                std::vector<Instance> Instances;
            };

            CommentatorMapInfo() : ServerPacket(SMSG_COMMENTATOR_MAP_INFO) { }

            WorldPacket const* Write() override;

            // Instance the client selects as its current one, 0 for none.
            uint64 CurrentInstanceGuid = 0;
            std::vector<Bracket> Brackets;
        };

        class CommentatorPlayerInfo final : public ServerPacket
        {
        public:
            // CommentatorGetPlayerInfo(team, index) returns Name, Team, KillingBlows, Deaths, DamageDone, HealingDone
            // and Class; the client does not use the other fields.
            struct PlayerEntry
            {
                ObjectGuid Guid;
                std::string Name;
                uint8 Race = 0;
                uint8 Class = 0;
                uint8 Gender = 0;
                uint32 Team = 0;
                uint32 KillingBlows = 0;
                uint32 Deaths = 0;
                uint32 DamageDone = 0;
                uint32 HealingDone = 0;
                bool Alive = false;
            };

            CommentatorPlayerInfo() : ServerPacket(SMSG_COMMENTATOR_PLAYER_INFO) { }

            WorldPacket const* Write() override;

            uint32 MapID = 0;
            InstanceKey Key;
            uint64 InstanceGuid = 0;
            // At most MAX_COMMENTATOR_PLAYERS_PER_TEAM entries per Team (0 or 1); Write() drops the rest.
            std::vector<PlayerEntry> Players;
        };
    }
}

#endif // CommentatorPackets_h__

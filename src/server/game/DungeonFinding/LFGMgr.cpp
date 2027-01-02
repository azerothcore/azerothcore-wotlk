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

#include "LFGMgr.h"
#include "BattlegroundMgr.h"
#include "CharacterCache.h"
#include "Chat.h"
#include "Common.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DatabaseEnv.h"
#include "DisableMgr.h"
#include "GameEventMgr.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceSaveMgr.h"
#include "LFGGroupData.h"
#include "LFGPlayerData.h"
#include "LFGQueue.h"
#include "Language.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "PlayerMovementMgr.h"
#include "QuestDef.h"
#include "RBAC.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "SpellAuras.h"
#include "Util.h"
#include "WorldConfig.h"
#include "WorldSession.h"
#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace lfg
{
    namespace
    {
        LfgState GetLeaveQueueGroupState(LFGMgr* mgr, ObjectGuid gguid)
        {
            LfgState oldState = mgr->GetOldState(gguid);
            if (oldState == LFG_STATE_DUNGEON || oldState == LFG_STATE_FINISHED_DUNGEON)
            {
                Group* group = sGroupMgr->GetGroupByGUID(gguid.GetCounter());
                if (group && group->isLFGGroup() && mgr->GetDungeon(gguid))
                    return oldState;
            }

            return LFG_STATE_NONE;
        }

        std::pair<uint8, uint8> GetDungeonLevelRange(LFGDungeonData const& dungeon, uint8 expansion)
        {
            if (LFGDungeonExpansionEntry const* expansionEntry = GetLFGDungeonExpansion(dungeon.id, expansion))
                return std::make_pair(uint8(expansionEntry->HardLevelMin), uint8(expansionEntry->HardLevelMax));

            return std::make_pair(dungeon.minlevel, dungeon.maxlevel);
        }

        uint32 GetLevelLockStatus(LFGDungeonData const& dungeon, DungeonProgressionRequirements const* ar,
            uint8 level, uint8 expansion, bool overrideDbcLevel)
        {
            if (overrideDbcLevel)
            {
                if (ar && ar->levelMin > 0 && ar->levelMin > level)
                    return LFG_LOCKSTATUS_TOO_LOW_LEVEL;

                if (ar && ar->levelMax > 0 && ar->levelMax < level)
                    return LFG_LOCKSTATUS_TOO_HIGH_LEVEL;

                return 0;
            }

            auto [minLevel, maxLevel] = GetDungeonLevelRange(dungeon, expansion);
            if (minLevel > level)
                return LFG_LOCKSTATUS_TOO_LOW_LEVEL;

            if (maxLevel < level)
                return LFG_LOCKSTATUS_TOO_HIGH_LEVEL;

            return 0;
        }

        void SendLfgGroupUpdate(ObjectGuid guid, LfgUpdateData const& data)
        {
            Player* player = ObjectAccessor::FindConnectedPlayer(guid);
            if (!player)
                return;

            // An update without dungeons ends the status. The group size may have changed since it began: end both.
            bool const clears = data.dungeons.empty();
            Group const* group = player->GetGroup();
            bool const party = !group || UsesPartyLfgUpdate(group);
            if (clears || party)
                player->GetSession()->SendLfgUpdateParty(data);

            if (clears || !party)
                player->GetSession()->SendLfgUpdatePlayer(data);
        }
    }

    bool UsesPartyLfgUpdate(Group const* group)
    {
        return group && (group->isRaidGroup() || group->GetMembersCount() > 1);
    }

    uint32 GetDungeonRewardXP(Player* player, Quest const* quest)
    {
        uint8 level = player->GetLevel();
        sScriptMgr->OnPlayerBeforeGetLevelForXPGain(player, level);
        if (level >= player->GetUInt32Value(PLAYER_FIELD_MAX_LEVEL) || player->IsQuestXPPaidAsMoney())
            return 0;

        return quest->XPValue(level);
    }

    LfgPlayerRewardData::LfgPlayerRewardData(Player* player, uint32 random, uint32 current, bool _done, Quest const* _quest):
        rdungeonEntry(random), sdungeonEntry(current), done(_done), quest(_quest),
        money(player->GetQuestWindowMoney(_quest)), xp(GetDungeonRewardXP(player, _quest)) { }

    LFGMgr::LFGMgr(): m_lfgProposalId(1), m_options(sWorld->getIntConfig(CONFIG_LFG_OPTIONSMASK)), m_Testing(sWorld->getBoolConfig(CONFIG_DEBUG_LFG))
    {
        for (uint8 team = 0; team < 2; ++team)
        {
            m_raidBrowserUpdateTimer[team] = 10000;
            m_raidBrowserLastUpdatedDungeonId[team] = 0;
        }
    }

    LFGMgr::~LFGMgr()
    {
        for (LfgRewardContainer::iterator itr = RewardMapStore.begin(); itr != RewardMapStore.end(); ++itr)
            delete itr->second;
    }

    LFGMgr* LFGMgr::instance()
    {
        static LFGMgr instance;
        return &instance;
    }

    void LFGMgr::_LoadFromDB(Field* fields, ObjectGuid guid)
    {
        if (!fields)
            return;

        if (!guid.IsGroup())
            return;

        SetLeader(guid, ObjectGuid::Create<HighGuid::Player>(fields[0].Get<uint32>()));

        uint32 dungeon = fields[17].Get<uint32>();
        uint8 state = fields[18].Get<uint8>();

        if (!dungeon || !state)
            return;

        SetDungeon(guid, dungeon);

        switch (state)
        {
            case LFG_STATE_DUNGEON:
            case LFG_STATE_FINISHED_DUNGEON:
                SetState(guid, (LfgState)state);
                break;
            default:
                break;
        }
    }

    void LFGMgr::_SaveToDB(ObjectGuid guid)
    {
        if (!guid.IsGroup())
            return;

        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_LFG_DATA);
        stmt->SetData(0, guid.GetCounter());
        stmt->SetData(1, GetDungeon(guid));
        stmt->SetData(2, GetState(guid));
        CharacterDatabase.Execute(stmt);
    }

    /// Load rewards for completing dungeons
    void LFGMgr::LoadRewards()
    {
        uint32 oldMSTime = getMSTime();

        for (LfgRewardContainer::iterator itr = RewardMapStore.begin(); itr != RewardMapStore.end(); ++itr)
            delete itr->second;
        RewardMapStore.clear();

        // ORDER BY is very important for GetRandomDungeonReward!
        QueryResult result = WorldDatabase.Query("SELECT dungeonId, maxLevel, firstQuestId, otherQuestId FROM lfg_dungeon_rewards ORDER BY dungeonId, maxLevel ASC");

        if (!result)
        {
            LOG_ERROR("lfg", ">> Loaded 0 lfg dungeon rewards. DB table `lfg_dungeon_rewards` is empty!");
            return;
        }

        uint32 count = 0;

        Field* fields = nullptr;
        do
        {
            fields = result->Fetch();
            uint32 dungeonId = fields[0].Get<uint32>();
            uint32 maxLevel = fields[1].Get<uint8>();
            uint32 firstQuestId = fields[2].Get<uint32>();
            uint32 otherQuestId = fields[3].Get<uint32>();

            if (!GetLFGDungeonEntry(dungeonId))
            {
                LOG_ERROR("lfg", "Dungeon {} specified in table `lfg_dungeon_rewards` does not exist!", dungeonId);
                continue;
            }

            if (!maxLevel || maxLevel > sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
            {
                if (!maxLevel || maxLevel > MAX_LEVEL)
                    LOG_ERROR("lfg", "Level {} specified for dungeon {} in table `lfg_dungeon_rewards` can never be reached!", maxLevel, dungeonId);
                else
                    LOG_DEBUG("lfg", "Level {} specified for dungeon {} in table `lfg_dungeon_rewards` is above MaxPlayerLevel, using MaxPlayerLevel instead.", maxLevel, dungeonId);

                maxLevel = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
            }

            if (!firstQuestId || !sObjectMgr->GetQuestTemplate(firstQuestId))
            {
                LOG_ERROR("lfg", "First quest {} specified for dungeon {} in table `lfg_dungeon_rewards` does not exist!", firstQuestId, dungeonId);
                continue;
            }

            if (otherQuestId && !sObjectMgr->GetQuestTemplate(otherQuestId))
            {
                LOG_ERROR("lfg", "Other quest {} specified for dungeon {} in table `lfg_dungeon_rewards` does not exist!", otherQuestId, dungeonId);
                otherQuestId = 0;
            }

            RewardMapStore.insert(LfgRewardContainer::value_type(dungeonId, new LfgReward(maxLevel, firstQuestId, otherQuestId)));
            ++count;
        } while (result->NextRow());

        LOG_INFO("server.loading", ">> Loaded {} LFG Dungeon Rewards in {} ms", count, GetMSTimeDiffToNow(oldMSTime));
        LOG_INFO("server.loading", " ");
    }

    void LFGMgr::AddDungeonCooldown(ObjectGuid guid, uint32 dungeonId)
    {
        if (!sWorld->getIntConfig(CONFIG_LFG_DUNGEON_SELECTION_COOLDOWN))
            return;

        DungeonCooldownStore[guid][dungeonId] = GameTime::Now();
    }

    void LFGMgr::CleanupDungeonCooldowns()
    {
        if (!sWorld->getIntConfig(CONFIG_LFG_DUNGEON_SELECTION_COOLDOWN))
            return;

        Seconds cooldownDuration = GetDungeonCooldownDuration();

        for (auto itPlayer = DungeonCooldownStore.begin(); itPlayer != DungeonCooldownStore.end(); )
        {
            for (auto itDungeon = itPlayer->second.begin(); itDungeon != itPlayer->second.end(); )
            {
                if (GameTime::HasElapsed(itDungeon->second, cooldownDuration))
                    itDungeon = itPlayer->second.erase(itDungeon);
                else
                    ++itDungeon;
            }

            if (itPlayer->second.empty())
                itPlayer = DungeonCooldownStore.erase(itPlayer);
            else
                ++itPlayer;
        }
    }

    void LFGMgr::ClearDungeonCooldowns()
    {
        DungeonCooldownStore.clear();
        _dungeonCooldownCleanupTimer = 0;
    }

    Seconds LFGMgr::GetDungeonCooldownDuration() const
    {
        return Seconds(sWorld->getIntConfig(CONFIG_LFG_DUNGEON_SELECTION_COOLDOWN) * MINUTE);
    }

    LfgDungeonSet LFGMgr::FilterCooldownDungeons(LfgDungeonSet const& dungeons, LfgRolesMap const& players)
    {
        if (!sWorld->getIntConfig(CONFIG_LFG_DUNGEON_SELECTION_COOLDOWN))
            return dungeons;

        Seconds cooldownDuration = GetDungeonCooldownDuration();

        LfgDungeonSet filtered;
        for (uint32 dungeonId : dungeons)
        {
            bool onCooldown = false;
            for (auto const& playerPair : players)
            {
                auto itPlayer = DungeonCooldownStore.find(playerPair.first);
                if (itPlayer != DungeonCooldownStore.end())
                {
                    auto itDungeon = itPlayer->second.find(dungeonId);
                    if (itDungeon != itPlayer->second.end() && !GameTime::HasElapsed(itDungeon->second, cooldownDuration))
                    {
                        onCooldown = true;
                        break;
                    }
                }
            }

            if (!onCooldown)
                filtered.insert(dungeonId);
        }

        // If all dungeons are on cooldown, return original set to avoid blocking the queue
        if (filtered.empty())
        {
            LOG_DEBUG("lfg", "LFGMgr::FilterCooldownDungeons: All {} dungeons on cooldown for group, bypassing cooldown filter", dungeons.size());
            return dungeons;
        }

        return filtered;
    }

    LFGDungeonData const* LFGMgr::GetLFGDungeon(uint32 id)
    {
        LFGDungeonContainer::const_iterator itr = LfgDungeonStore.find(id);
        if (itr != LfgDungeonStore.end())
            return &(itr->second);

        return nullptr;
    }

    void LFGMgr::LoadLFGDungeons(bool reload /* = false */)
    {
        uint32 oldMSTime = getMSTime();

        LfgDungeonStore.clear();

        // Initialize Dungeon map with data from dbcs
        for (uint32 i = 0; i < sLFGDungeonStore.GetNumRows(); ++i)
        {
            LFGDungeonEntry const* dungeon = sLFGDungeonStore.LookupEntry(i);
            if (!dungeon)
                continue;

            switch (dungeon->TypeID)
            {
                case LFG_TYPE_DUNGEON:
                case LFG_TYPE_HEROIC:
                case LFG_TYPE_RAID:
                case LFG_TYPE_RANDOM:
                    LfgDungeonStore[dungeon->ID] = LFGDungeonData(dungeon);
                    break;
            }
        }

        // Fill teleport locations from DB
        //                                                   0          1           2           3            4
        QueryResult result = WorldDatabase.Query("SELECT dungeonId, position_x, position_y, position_z, orientation FROM lfg_dungeon_template");

        if (!result)
        {
            LOG_ERROR("lfg", ">> Loaded 0 LFG Entrance Positions. DB Table `lfg_dungeon_template` Is Empty!");
            LOG_INFO("server.loading", " ");
            return;
        }

        uint32 count = 0;

        do
        {
            Field* fields = result->Fetch();
            uint32 dungeonId = fields[0].Get<uint32>();
            LFGDungeonContainer::iterator dungeonItr = LfgDungeonStore.find(dungeonId);
            if (dungeonItr == LfgDungeonStore.end())
            {
                LOG_ERROR("lfg", "table `lfg_dungeon_template` contains coordinates for wrong dungeon {}", dungeonId);
                continue;
            }

            LFGDungeonData& data = dungeonItr->second;
            data.x = fields[1].Get<float>();
            data.y = fields[2].Get<float>();
            data.z = fields[3].Get<float>();
            data.o = fields[4].Get<float>();

            ++count;
        } while (result->NextRow());

        LOG_INFO("server.loading", ">> Loaded {} LFG Entrance Positions in {} ms", count, GetMSTimeDiffToNow(oldMSTime));
        LOG_INFO("server.loading", " ");

        // Fill all other teleport coords from areatriggers
        for (LFGDungeonContainer::iterator itr = LfgDungeonStore.begin(); itr != LfgDungeonStore.end(); ++itr)
        {
            LFGDungeonData& dungeon = itr->second;

            // No teleport coords in database, load from areatriggers
            if (dungeon.type != LFG_TYPE_RANDOM && dungeon.x == 0.0f && dungeon.y == 0.0f && dungeon.z == 0.0f)
            {
                AreaTriggerTeleport const* at = sObjectMgr->GetMapEntranceTrigger(dungeon.map);
                if (!at)
                {
                    LOG_ERROR("lfg", "LFGMgr::LoadLFGDungeons: Failed to load dungeon {}, cant find areatrigger for map {}", dungeon.name, dungeon.map);
                    continue;
                }

                dungeon.map = at->target_mapId;
                dungeon.x = at->target_X;
                dungeon.y = at->target_Y;
                dungeon.z = at->target_Z;
                dungeon.o = at->target_Orientation;
            }

            if (dungeon.type != LFG_TYPE_RANDOM)
                CachedDungeonMapStore[dungeon.group].insert(dungeon.id);
            CachedDungeonMapStore[0].insert(dungeon.id);
        }

        if (reload)
        {
            CachedDungeonMapStore.clear();
            // Recalculate locked dungeons
            for (LfgPlayerDataContainer::const_iterator it = PlayersStore.begin(); it != PlayersStore.end(); ++it)
                if (Player* player = ObjectAccessor::FindConnectedPlayer(it->first))
                    InitializeLockedDungeons(player, nullptr);
        }
    }

    void LFGMgr::Update(uint32 tdiff, uint8 task)
    {
        if (!isOptionEnabled(LFG_OPTION_ENABLE_DUNGEON_FINDER | LFG_OPTION_ENABLE_RAID_BROWSER | LFG_OPTION_ENABLE_SEASONAL_BOSSES))
            return;

        if (task == 0)
        {
            time_t currTime = GameTime::GetGameTime().count();

            RemoveObsoleteRoleChecks(currTime);

            // Remove obsolete proposals
            for (LfgProposalContainer::iterator it = ProposalsStore.begin(); it != ProposalsStore.end();)
            {
                LfgProposalContainer::iterator itRemove = it++;
                if (itRemove->second.cancelTime < currTime)
                    RemoveProposal(itRemove, LFG_UPDATETYPE_PROPOSAL_FAILED);
            }

            // Remove obsolete kicks
            for (LfgPlayerBootContainer::iterator it = BootsStore.begin(); it != BootsStore.end();)
            {
                LfgPlayerBootContainer::iterator itBoot = it++;
                LfgPlayerBoot& boot = itBoot->second;
                if (boot.cancelTime < currTime)
                {
                    boot.inProgress = false;
                    for (LfgAnswerContainer::const_iterator itVotes = boot.votes.begin(); itVotes != boot.votes.end(); ++itVotes)
                    {
                        ObjectGuid pguid = itVotes->first;
                        if (pguid != boot.victim)
                            SendLfgBootProposalUpdate(pguid, boot);
                    }
                    SetVoteKick(itBoot->first, false);
                    BootsStore.erase(itBoot);
                }
            }

            // Cleanup expired dungeon cooldowns periodically (FilterCooldownDungeons checks expiry directly)
            _dungeonCooldownCleanupTimer += tdiff;
            if (_dungeonCooldownCleanupTimer >= DUNGEON_COOLDOWN_CLEANUP_INTERVAL)
            {
                _dungeonCooldownCleanupTimer = 0;
                if (!DungeonCooldownStore.empty())
                    CleanupDungeonCooldowns();
            }
        }
        else if (task == 1)
        {
            this->lastProposalId = m_lfgProposalId; // pussywizard: task 2 is done independantly, store previous value in LFGMgr for future use
            uint8 newGroupsProcessed = 0;
            // Check if a proposal can be formed with the new groups being added
            for (LfgQueueContainer::iterator it = QueuesStore.begin(); it != QueuesStore.end(); ++it)
            {
                newGroupsProcessed += it->second.FindGroups();
                if (newGroupsProcessed)
                    break;
            }

            // Update all players status queue info
            if (!newGroupsProcessed) // don't do this on updates that precessed groups (performance)
                for (LfgQueueContainer::iterator it = QueuesStore.begin(); it != QueuesStore.end(); ++it)
                    it->second.UpdateQueueTimers(tdiff);
        }
        else if (task == 2)
        {
            if (lastProposalId != m_lfgProposalId)
            {
                // pussywizard: only one proposal can be created in World::Update (during maps update), and it has id == m_lfgProposalId, so try to find only that one, dunno why for loop here xD
                for (LfgProposalContainer::const_iterator itProposal = ProposalsStore.find(m_lfgProposalId); itProposal != ProposalsStore.end(); ++itProposal)
                {
                    uint32 proposalId = itProposal->first;
                    LfgProposal& proposal = ProposalsStore[proposalId];

                    ObjectGuid guid;
                    for (LfgProposalPlayerContainer::const_iterator itPlayers = proposal.players.begin(); itPlayers != proposal.players.end(); ++itPlayers)
                    {
                        guid = itPlayers->first;
                        SetState(guid, LFG_STATE_PROPOSAL);
                        if (ObjectGuid gguid = GetGroup(guid))
                        {
                            SetState(gguid, LFG_STATE_PROPOSAL);
                            SendLfgGroupUpdate(guid,
                                LfgUpdateData(LFG_UPDATETYPE_PROPOSAL_BEGIN, GetSelectedDungeons(guid),
                                    GetComment(guid)));
                        }
                        else
                            SendLfgUpdatePlayer(guid, LfgUpdateData(LFG_UPDATETYPE_PROPOSAL_BEGIN, GetSelectedDungeons(guid), GetComment(guid)));
                        SendLfgUpdateProposal(guid, proposal);
                    }

                    if (proposal.state == LFG_PROPOSAL_SUCCESS) // pussywizard: no idea what's the purpose of this xD
                        UpdateProposal(proposalId, guid, true);
                }
            }

            UpdateRaidBrowser(tdiff);
        }
    }

    /**
        Generate the dungeon lock map for a given player

       @param[in]     player Player we need to initialize the lock status map
    */
    void LFGMgr::InitializeLockedDungeons(Player* player, Group const* group)
    {
        ObjectGuid guid = player->GetGUID();

        uint8 level = player->GetLevel();
        uint8 expansion = player->GetSession()->Expansion();
        LfgDungeonSet const& dungeons = GetDungeonsByRandom(0);
        LfgLockMap lock;

        bool onlySeasonalBosses = m_options == LFG_OPTION_ENABLE_SEASONAL_BOSSES;

        float avgItemLevel = player->GetAverageItemLevelForDF();
        bool const overrideDbcLevel =
            sWorld->getBoolConfig(CONFIG_DUNGEON_ACCESS_REQUIREMENTS_LFG_DBC_LEVEL_OVERRIDE);
        std::vector<LFGDungeonData const*> unlockedRandoms;

        for (LfgDungeonSet::const_iterator it = dungeons.begin(); it != dungeons.end(); ++it)
        {
            LFGDungeonData const* dungeon = GetLFGDungeon(*it);
            if (!dungeon) // should never happen - We provide a list from sLFGDungeonStore
                continue;
            MapEntry const* mapEntry = sMapStore.LookupEntry(dungeon->map);
            DungeonProgressionRequirements const* ar = sObjectMgr->GetAccessRequirement(dungeon->map, Difficulty(dungeon->difficulty));

            uint32 lockData = 0;

            if (!player->GetSession()->HasPermission(rbac::RBAC_PERM_JOIN_DUNGEON_FINDER))
                lockData = LFG_LOCKSTATUS_RAID_LOCKED;
            else if (dungeon->expansion > expansion || (onlySeasonalBosses && !dungeon->seasonal))
                lockData = LFG_LOCKSTATUS_INSUFFICIENT_EXPANSION;
            else if (IsDungeonDisabled(dungeon->map, dungeon->difficulty))
                lockData = LFG_LOCKSTATUS_RAID_LOCKED;
            else if (uint32 levelLock = GetLevelLockStatus(*dungeon, ar, level, expansion, overrideDbcLevel))
                lockData = levelLock;
            else if (dungeon->seasonal && !IsSeasonActive(dungeon->id))
                lockData = LFG_LOCKSTATUS_NOT_IN_SEASON;
            else if (player->IsClass(CLASS_DEATH_KNIGHT) && !player->IsGameMaster() &&!(player->IsQuestRewarded(13188) || player->IsQuestRewarded(13189)))
                lockData = LFG_LOCKSTATUS_QUEST_NOT_COMPLETED;
            else if (ar)
            {
                // Check required items
                for (ProgressionRequirement const* itemRequirement : ar->items)
                {
                    if (!itemRequirement->checkLeaderOnly || !group || group->GetLeaderGUID() == player->GetGUID())
                    {
                        if (itemRequirement->faction == TEAM_NEUTRAL || itemRequirement->faction == player->GetTeamId(true))
                        {
                            if (!player->HasItemCount(itemRequirement->id, 1))
                            {
                                lockData = LFG_LOCKSTATUS_MISSING_ITEM;
                                break;
                            }
                        }
                    }
                }

                //Check for quests
                for (ProgressionRequirement const* questRequirement : ar->quests)
                {
                    if (!questRequirement->checkLeaderOnly || !group || group->GetLeaderGUID() == player->GetGUID())
                    {
                        if (questRequirement->faction == TEAM_NEUTRAL || questRequirement->faction == player->GetTeamId(true))
                        {
                            if (!player->GetQuestRewardStatus(questRequirement->id))
                            {
                                lockData = LFG_LOCKSTATUS_QUEST_NOT_COMPLETED;
                                break;
                            }
                        }
                    }
                }

                //Check for ilvl
                if (ar->reqItemLevel && (float)ar->reqItemLevel > avgItemLevel)
                {
                    lockData = LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE;
                }

                //Check if player has the required achievements
                for (ProgressionRequirement const* achievementRequirement : ar->achievements)
                {
                    if (!achievementRequirement->checkLeaderOnly || !group || group->GetLeaderGUID() == player->GetGUID())
                    {
                        if (achievementRequirement->faction == TEAM_NEUTRAL || achievementRequirement->faction == player->GetTeamId(true))
                        {
                            if (!player->HasAchieved(achievementRequirement->id))
                            {
                                lockData = LFG_LOCKSTATUS_MISSING_ACHIEVEMENT;
                                break;
                            }
                        }
                    }
                }
            }

            // Last, because the save alone doesn't keep a heroic out of a random queue (CONFIG_LFG_ALLOW_COMPLETED)
            if (!lockData && dungeon->difficulty > DUNGEON_DIFFICULTY_NORMAL && (!mapEntry || !mapEntry->IsRaid()) &&
                sInstanceSaveMgr->PlayerIsPermBoundToInstance(player->GetGUID(), dungeon->map,
                    Difficulty(dungeon->difficulty)))
                lockData = LFG_LOCKSTATUS_RAID_LOCKED;

            sScriptMgr->OnInitializeLockedDungeons(player, level, lockData, dungeon);

            /* TODO VoA closed if WG is not under team control (LFG_LOCKSTATUS_RAID_LOCKED)
                lockData = LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE;
                lockData = LFG_LOCKSTATUS_TOO_HIGH_GEAR_SCORE;
                lockData = LFG_LOCKSTATUS_ATTUNEMENT_TOO_LOW_LEVEL;
                lockData = LFG_LOCKSTATUS_ATTUNEMENT_TOO_HIGH_LEVEL;
            */

            if (lockData)
                lock[dungeon->Entry()] = lockData;
            else if (dungeon->type == LFG_TYPE_RANDOM && dungeon->group)
                unlockedRandoms.push_back(dungeon);
        }

        // A random dungeon is offered unless its own entry is locked, so lock it when no dungeon behind it is left
        bool const allowCompleted = sWorld->getBoolConfig(CONFIG_LFG_ALLOW_COMPLETED);
        for (LFGDungeonData const* randomDungeon : unlockedRandoms)
        {
            bool joinable = false;
            std::map<uint32, uint32> reasons;
            for (uint32 dungeonId : GetDungeonsByRandom(randomDungeon->id))
            {
                LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId);
                if (!dungeon)
                    continue;

                // A completed heroic can still come up in a random queue, see GetCompatibleDungeons
                auto itr = lock.find(dungeon->Entry());
                joinable = itr == lock.end() || (allowCompleted && itr->second == LFG_LOCKSTATUS_RAID_LOCKED &&
                    !IsDungeonDisabled(dungeon->map, dungeon->difficulty));
                if (joinable)
                    break;

                ++reasons[itr->second];
            }

            if (joinable || reasons.empty())
                continue;

            // Show the reason that most of the dungeons have
            lock[randomDungeon->Entry()] = std::max_element(reasons.begin(), reasons.end(),
                [](auto const& left, auto const& right) { return left.second < right.second; })->first;
        }

        sScriptMgr->OnAfterInitializeLockedDungeons(player);

        SetLockedDungeons(guid, lock);
    }

    /**
        Adds the player/group to lfg queue. If player is in a group then it is the leader
        of the group tying to join the group. Join conditions are checked before adding
        to the new queue.

       @param[in]     player Player trying to join (or leader of group trying to join)
       @param[in]     roles Player selected roles
       @param[in]     dungeons Dungeons the player/group is applying for
       @param[in]     comment Player selected comment
    */
    void LFGMgr::JoinLfg(Player* player, uint8 roles, LfgDungeonSet& dungeons, std::string const& comment)
    {
        if (!player || dungeons.empty())
            return;

        Group* grp = player->GetGroup();
        ObjectGuid guid = player->GetGUID();
        ObjectGuid gguid = grp ? grp->GetGUID() : guid;
        LfgJoinResultData joinData;
        LfgGuidSet players;
        uint32 rDungeonId = 0;
        bool isContinue = grp && grp->isLFGGroup() && GetState(gguid) != LFG_STATE_FINISHED_DUNGEON;

        if (grp && (grp->isBGGroup() || grp->isBFGroup()))
            return;

        roles = FilterClassRoles(player, roles);
        // The role check of a group refuses a missing role itself, and its leader needs none in the raid browser
        if (!grp && !(roles & (PLAYER_ROLE_TANK | PLAYER_ROLE_HEALER | PLAYER_ROLE_DAMAGE)))
            return;

        if (!sScriptMgr->OnPlayerCanJoinLfg(player, roles, dungeons, comment))
            return;

        // pussywizard: can't join LFG/LFR while using LFR
        if (GetState(player->GetGUID()) == LFG_STATE_RAIDBROWSER)
        {
            LfgDungeonSet tmp;
            SendRaidBrowserJoinedPacket(player, tmp, ""); // the df "eye" can disappear in various case, resend if needed
            return;
        }

        // Do not allow to change dungeon in the middle of a current dungeon
        if (isContinue)
        {
            dungeons.clear();
            dungeons.insert(GetDungeon(gguid));
        }

        LfgState state = GetState(gguid);
        switch (state)
        {
            case LFG_STATE_ROLECHECK: // if joining again during rolecheck (eg. many players clicked continue inside instance)
                if (gguid.IsGroup())
                    UpdateRoleCheck(gguid); // abort role check and remove from RoleChecksStore
                break;
            case LFG_STATE_QUEUED: // joining again while in a queue
                {
                    LFGQueue& queue = GetQueue(gguid);
                    queue.RemoveFromQueue(gguid);
                }
                break;
            case LFG_STATE_PROPOSAL: // if joining again during proposal
                joinData.result = LFG_JOIN_INTERNAL_ERROR;
                break;
            /*case LFG_STATE_FINISHED_DUNGEON:
                if (grp && grp->isLFGGroup())
                    joinData.result = LFG_JOIN_PARTY_NOT_MEET_REQS;
                break;
            */
            default:
                break;
        }

        // Check if all dungeons are valid
        bool isRaid = false;
        if (joinData.result == LFG_JOIN_OK)
        {
            bool isDungeon = false;
            for (LfgDungeonSet::const_iterator it = dungeons.begin(); it != dungeons.end() && joinData.result == LFG_JOIN_OK; ++it)
            {
                LfgType type = GetDungeonType(*it);
                switch (type)
                {
                    case LFG_TYPE_RANDOM:
                        if (dungeons.size() > 1)               // Only allow 1 random dungeon
                        {
                            joinData.result = LFG_JOIN_DUNGEON_INVALID;
                        }
                        else
                        {
                            rDungeonId = (*dungeons.begin());
                            sScriptMgr->OnPlayerQueueRandomDungeon(player, rDungeonId);
                        }
                        [[fallthrough]]; // On purpose (Random can only be dungeon or heroic dungeon)
                    case LFG_TYPE_HEROIC:
                    case LFG_TYPE_DUNGEON:
                        if (isRaid)
                        {
                            joinData.result = LFG_JOIN_MIXED_RAID_DUNGEON;
                        }
                        isDungeon = true;
                        break;
                    case LFG_TYPE_RAID:
                        if (isDungeon)
                        {
                            joinData.result = LFG_JOIN_MIXED_RAID_DUNGEON;
                        }
                        isRaid = true;
                        break;
                    default:
                        LOG_ERROR("lfg", "Wrong dungeon type {} for dungeon {}", type, *it);
                        joinData.result = LFG_JOIN_DUNGEON_INVALID;
                        break;
                }
            }

            if (isRaid && joinData.result == LFG_JOIN_OK && !isOptionEnabled(LFG_OPTION_ENABLE_RAID_BROWSER))
                joinData.result = LFG_JOIN_NOT_MEET_REQS;
        }

        if (!isRaid && joinData.result == LFG_JOIN_OK)
        {
            // Check player or group member restrictions
            if (!player->GetSession()->HasPermission(rbac::RBAC_PERM_JOIN_DUNGEON_FINDER))
            {
                joinData.result = LFG_JOIN_NOT_MEET_REQS;
            }
            else if (player->InBattleground() || (player->InBattlegroundQueue() && !sWorld->getBoolConfig(CONFIG_ALLOW_JOIN_BG_AND_LFG)))
            {
                joinData.result = LFG_JOIN_USING_BG_SYSTEM;
            }
            else if (player->HasAura(LFG_SPELL_DUNGEON_DESERTER))
            {
                joinData.result = LFG_JOIN_DESERTER;
            }
            else if (dungeons.empty())
            {
                joinData.result = LFG_JOIN_NOT_MEET_REQS;
            }
            else if (grp)
            {
                if (grp->GetMembersCount() > MAXGROUPSIZE)
                    joinData.result = LFG_JOIN_TOO_MUCH_MEMBERS;
                else
                {
                    uint8 memberCount = 0;
                    for (GroupReference* itr = grp->GetFirstMember(); itr != nullptr && joinData.result == LFG_JOIN_OK; itr = itr->next())
                    {
                        if (Player* plrg = itr->GetSource())
                        {
                            if (!plrg->GetSession()->HasPermission(rbac::RBAC_PERM_JOIN_DUNGEON_FINDER))
                            {
                                joinData.result = LFG_JOIN_PARTY_NOT_MEET_REQS;
                            }
                            else if (plrg->HasAura(LFG_SPELL_DUNGEON_DESERTER))
                            {
                                joinData.result = LFG_JOIN_PARTY_DESERTER;
                            }
                            else if (plrg->InBattleground() || (plrg->InBattlegroundQueue() && !sWorld->getBoolConfig(CONFIG_ALLOW_JOIN_BG_AND_LFG)))
                            {
                                joinData.result = LFG_JOIN_USING_BG_SYSTEM;
                            }

                            ++memberCount;
                            players.insert(plrg->GetGUID());
                        }
                    }

                    if (joinData.result == LFG_JOIN_OK && memberCount != grp->GetMembersCount())
                        joinData.result = LFG_JOIN_DISCONNECTED;
                }
            }
            else
                players.insert(player->GetGUID());

            // Declines block all queues. The aura also comes from MakeNewGroup and only blocks random queues.
            if (joinData.result == LFG_JOIN_OK && !isContinue)
            {
                time_t const now = GameTime::GetGameTime().count();
                if (IsDungeonQueueBlockedByCooldown(rDungeonId,
                        player->HasAura(LFG_SPELL_DUNGEON_COOLDOWN), PlayersStore[guid].HasDeclineCooldown(now)))
                    joinData.result = LFG_JOIN_RANDOM_COOLDOWN;
                else if (grp)
                {
                    for (GroupReference* itr = grp->GetFirstMember(); itr != nullptr && joinData.result == LFG_JOIN_OK; itr = itr->next())
                        if (Player* plrg = itr->GetSource())
                            if (IsDungeonQueueBlockedByCooldown(rDungeonId,
                                    plrg->HasAura(LFG_SPELL_DUNGEON_COOLDOWN),
                                    PlayersStore[plrg->GetGUID()].HasDeclineCooldown(now)))
                                joinData.result = LFG_JOIN_PARTY_RANDOM_COOLDOWN;
                }
            }
        }

        if (isRaid)
            players.insert(player->GetGUID());

        if (joinData.result == LFG_JOIN_OK)
        {
            // Expand random dungeons and check restrictions
            if (rDungeonId)
                dungeons = GetDungeonsByRandom(rDungeonId);

            // if we have lockmap then there are no compatible dungeons
            // xinef: dont check compatibile dungeons for already running group (bind problems)
            if (!isContinue)
            {
                GetCompatibleDungeons(dungeons, players, joinData.lockmap, rDungeonId);
                if (dungeons.empty())
                    joinData.result = grp ? LFG_JOIN_PARTY_NOT_MEET_REQS : LFG_JOIN_NOT_MEET_REQS;
            }
        }

        // pussywizard:
        if (isRaid && grp && (grp->isLFGGroup() || guid != grp->GetLeaderGUID()))
            return;

         // Do not allow to change dungeon in the middle of a current dungeon
        if (!isRaid && isContinue && grp->GetMembersCount() == 5)
        {
            dungeons.clear();
            dungeons.insert(GetDungeon(gguid));
            joinData.result = LFG_JOIN_PARTY_NOT_MEET_REQS;
        }

        // Can't join. Send result
        if (joinData.result != LFG_JOIN_OK)
        {
            LOG_DEBUG("lfg", "LFGMgr::Join: [{}] joining with {} members. result: {}", guid.ToString(), grp ? grp->GetMembersCount() : 1, joinData.result);
            if (!dungeons.empty())                             // Only should show lockmap when have no dungeons available
                joinData.lockmap.clear();
            player->GetSession()->SendLfgJoinResult(joinData);
            return;
        }

        SetComment(guid, comment);
        std::string const& lfgComment = GetComment(guid);

        if (isRaid)
        {
            if (grp)
                roles = PLAYER_ROLE_LEADER;
            else
                roles &= (PLAYER_ROLE_TANK | PLAYER_ROLE_HEALER | PLAYER_ROLE_DAMAGE);
            if (!roles)
                return;
            JoinRaidBrowser(player, roles, dungeons, lfgComment);
            SetState(guid, LFG_STATE_RAIDBROWSER);
            SendRaidBrowserJoinedPacket(player, dungeons, lfgComment);
            return;
        }

        if (grp)                                               // Begin rolecheck
        {
            LfgDungeonSet roleCheckDungeons = dungeons;
            if (rDungeonId)
            {
                dungeons.clear();
                dungeons.insert(rDungeonId);
            }

            SetState(gguid, LFG_STATE_ROLECHECK);
            // Send update to player
            LfgUpdateData updateData = LfgUpdateData(LFG_UPDATETYPE_JOIN_QUEUE, dungeons, lfgComment);
            bool partyUpdate = UsesPartyLfgUpdate(grp);
            for (GroupReference* itr = grp->GetFirstMember(); itr != nullptr; itr = itr->next())
            {
                if (Player* plrg = itr->GetSource())
                {
                    ObjectGuid pguid = plrg->GetGUID();
                    if (partyUpdate)
                        plrg->GetSession()->SendLfgUpdateParty(updateData);
                    else
                        plrg->GetSession()->SendLfgUpdatePlayer(updateData);

                    SetState(pguid, LFG_STATE_ROLECHECK);
                    if (!isContinue)
                        SetSelectedDungeons(pguid, dungeons);
                }
            }
            BeginRoleCheck(gguid, guid, roles, players, roleCheckDungeons, rDungeonId);
        }
        else                                                   // Add player to queue
        {
            LfgRolesMap rolesMap;
            rolesMap[guid] = roles;
            LFGQueue& queue = GetQueue(guid);
            queue.AddQueueData(guid, GameTime::GetGameTime().count(), dungeons, rolesMap);

            if (!isContinue)
            {
                if (rDungeonId)
                {
                    dungeons.clear();
                    dungeons.insert(rDungeonId);
                }
                SetSelectedDungeons(guid, dungeons);
            }
            // Send update to player
            player->GetSession()->SendLfgJoinResult(joinData);
            player->GetSession()->SendLfgUpdatePlayer(LfgUpdateData(LFG_UPDATETYPE_JOIN_QUEUE, dungeons, lfgComment));
            SetState(guid, LFG_STATE_QUEUED);
            SetRoles(guid, roles);
        }
    }

    void LFGMgr::ToggleTesting()
    {
        if (sWorld->getBoolConfig(CONFIG_DEBUG_LFG))
        {
            m_Testing = true;
            ChatHandler(nullptr).SendWorldText(LANG_DEBUG_LFG_CONF);
        }
        else
        {
            m_Testing = !m_Testing;
            ChatHandler(nullptr).SendWorldText(m_Testing ? LANG_DEBUG_LFG_ON : LANG_DEBUG_LFG_OFF);
        }
    }

    /**
        Leaves Dungeon System. Player/Group is removed from queue, rolechecks, proposals
        or votekicks. Player or group needs to be not nullptr and using Dungeon System

       @param[in]     guid Player or group guid
    */
    void LFGMgr::LeaveLfg(ObjectGuid guid)
    {
        LOG_DEBUG("lfg", "LFGMgr::Leave: [{}]", guid.ToString());
        ObjectGuid gguid = guid.IsGroup() ? guid : GetGroup(guid);
        LfgState state = GetState(guid);
        switch (state)
        {
            case LFG_STATE_QUEUED:
                if (gguid)
                {
                    LFGQueue& queue = GetQueue(gguid);
                    queue.RemoveFromQueue(gguid);
                    LfgState newState = GetLeaveQueueGroupState(this, gguid);
                    SetState(gguid, newState);
                    LfgGuidSet const& players = GetPlayers(gguid);
                    for (LfgGuidSet::const_iterator it = players.begin(); it != players.end(); ++it)
                    {
                        SetState(*it, newState);
                        SendLfgGroupUpdate(*it, LfgUpdateData(LFG_UPDATETYPE_REMOVED_FROM_QUEUE));
                    }
                }
                else
                {
                    LFGQueue& queue = GetQueue(guid);
                    queue.RemoveFromQueue(guid);
                    SendLfgUpdatePlayer(guid, LfgUpdateData(LFG_UPDATETYPE_REMOVED_FROM_QUEUE));
                    SetState(guid, LFG_STATE_NONE);
                }
                break;
            case LFG_STATE_ROLECHECK:
                if (gguid)
                    UpdateRoleCheck(gguid);                    // No player to update role = LFG_ROLECHECK_ABORTED
                break;
            case LFG_STATE_PROPOSAL:
                {
                    // Remove from Proposals
                    LfgProposalContainer::iterator it = ProposalsStore.begin();
                    ObjectGuid pguid = gguid == guid ? GetLeader(gguid) : guid;
                    while (it != ProposalsStore.end())
                    {
                        LfgProposalPlayerContainer::iterator itPlayer = it->second.players.find(pguid);
                        if (itPlayer != it->second.players.end())
                        {
                            // Mark the player/leader of group who left as didn't accept the proposal
                            itPlayer->second.accept = LFG_ANSWER_DENY;
                            break;
                        }
                        ++it;
                    }

                    // Remove from queue - if proposal is found, RemoveProposal will call RemoveFromQueue
                    if (it != ProposalsStore.end())
                        RemoveProposal(it, LFG_UPDATETYPE_PROPOSAL_DECLINED);
                    break;
                }
            case LFG_STATE_NONE:
                break;
            case LFG_STATE_DUNGEON:
            case LFG_STATE_FINISHED_DUNGEON:
            case LFG_STATE_BOOT:
                if (guid != gguid) // Player
                    SetState(guid, LFG_STATE_NONE);
                break;
            case LFG_STATE_RAIDBROWSER:
                LeaveRaidBrowser(guid);
                SetCanOverrideRBState(guid, true);
                SetState(guid, LFG_STATE_NONE);
                SetCanOverrideRBState(guid, false);
                SendLfgUpdatePlayer(guid, LfgUpdateData(LFG_UPDATETYPE_REMOVED_FROM_QUEUE));
                SendLfgUpdateParty(guid, LfgUpdateData(LFG_UPDATETYPE_REMOVED_FROM_QUEUE));
                break;
        }
    }

    void LFGMgr::JoinRaidBrowser(Player* player, uint8 roles, LfgDungeonSet& dungeons, std::string comment)
    {
        RBEntryInfo entry(roles, comment);
        for (LfgDungeonSet::const_iterator itr = dungeons.begin(); itr != dungeons.end(); ++itr)
            if (GetLFGDungeon(*itr)) // ensure dungeon data exists for such dungeon id
            {
                RaidBrowserStore[player->GetTeamId()][*itr][player->GetGUID()] = entry;
                RBUsedDungeonsStore[player->GetTeamId()].insert(*itr);
            }
    }

    void LFGMgr::LeaveRaidBrowser(ObjectGuid guid)
    {
        for (uint8 team = 0; team < 2; ++team)
            for (RBStoreMap::iterator itr = RaidBrowserStore[team].begin(); itr != RaidBrowserStore[team].end(); ++itr)
                itr->second.erase(guid);
    }

    void LFGMgr::SendRaidBrowserJoinedPacket(Player* p, LfgDungeonSet& dungeons, std::string comment)
    {
        if (dungeons.empty())
        {
            RBEntryInfoMap::iterator iter;
            uint8 team = p->GetTeamId();
            bool setComment = true;
            for (RBStoreMap::iterator itr = RaidBrowserStore[team].begin(); itr != RaidBrowserStore[team].end(); ++itr)
                if ((iter = itr->second.find(p->GetGUID())) != itr->second.end())
                {
                    dungeons.insert(itr->first);
                    if (setComment)
                    {
                        comment = iter->second.comment;
                        setComment = false;
                    }
                }
        }
        LfgJoinResultData joinData;
        p->GetSession()->SendLfgJoinResult(joinData);
        LfgUpdateData updateData = LfgUpdateData(LFG_UPDATETYPE_JOIN_RAIDBROWSER, dungeons, comment);
        if (UsesPartyLfgUpdate(p->GetGroup()))
            p->GetSession()->SendLfgUpdateParty(updateData);
        else
            p->GetSession()->SendLfgUpdatePlayer(updateData);
    }

    void LFGMgr::LfrSearchAdd(Player* p, uint32 dungeonId)
    {
        RBSearchersStore[p->GetTeamId()][p->GetGUID()] = dungeonId;
    }

    void LFGMgr::LfrSearchRemove(Player* p)
    {
        RBSearchersStore[p->GetTeamId()].erase(p->GetGUID());
    }

    void LFGMgr::SendRaidBrowserCachedList(Player* player, uint32 dungeonId)
    {
        RBCacheMap::iterator itr = RBCacheStore[player->GetTeamId()].find(dungeonId);
        if (itr != RBCacheStore[player->GetTeamId()].end())
        {
            player->SendDirectMessage(&(itr->second));
            return;
        }
        // send empty packet if cache not found
        WorldPacket data(SMSG_UPDATE_LFG_LIST, 1000);
        data << (uint32)LFG_TYPE_RAID;
        data << (uint32)dungeonId;
        data << (uint8)0;
        data << (uint32)0;
        data << (uint32)0;
        data << (uint32)0;
        data << (uint32)0;
        player->SendDirectMessage(&data);
    }

    static RBInternalInfo BuildRBInternalInfo(Player* player, std::string const& comment, ObjectGuid groupGuid,
        bool isGroupLeader, uint8 roles, uint32 encounterMask = 0, ObjectGuid instanceGuid = ObjectGuid::Empty)
    {
        auto rating = [player](CombatRating cr)
        {
            return player->GetUInt32Value(PLAYER_FIELD_COMBAT_RATING_1 + static_cast<uint16>(cr));
        };

        uint8 talents[3] = { 0, 0, 0 };
        player->GetTalentTreePoints(talents);

        int32 spellDamage = player->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_ALL);
        int32 spellHeal = player->SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_ALL);
        // regen fields are per second, the client exposes these values as mana per 5 seconds
        float mp5 = player->GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER) * 5.0f;
        float mp5combat = player->GetFloatValue(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER) * 5.0f;
        float baseAP = player->GetTotalAttackPowerValue(BASE_ATTACK);
        float rangedAP = player->GetTotalAttackPowerValue(RANGED_ATTACK);

        uint32 maxPower = 0;
        if (player->IsClass(CLASS_DRUID))
            maxPower = player->GetMaxPower(POWER_MANA);
        else if (player->getPowerType() == POWER_RAGE || player->getPowerType() == POWER_RUNIC_POWER)
            maxPower = player->GetMaxPower(player->getPowerType()) / 10;
        else
            maxPower = player->GetMaxPower(player->getPowerType());

        return RBInternalInfo(player->GetGUID(), comment, isGroupLeader, groupGuid, roles, encounterMask, instanceGuid,
            1, player->GetLevel(), player->getClass(), player->getRace(), player->GetAverageItemLevel(),
            talents, player->GetAreaId(), player->GetArmor(),
            uint32(std::max<int32>(0, spellDamage)), uint32(std::max<int32>(0, spellHeal)),
            rating(CR_CRIT_MELEE), rating(CR_CRIT_RANGED), rating(CR_CRIT_SPELL),
            std::max<float>(0.0f, mp5), std::max<float>(0.0f, mp5combat),
            std::max<uint32>(baseAP, rangedAP), uint32(player->GetStat(STAT_AGILITY)), player->GetMaxHealth(), maxPower,
            rating(CR_DEFENSE_SKILL), rating(CR_DODGE), rating(CR_BLOCK), rating(CR_PARRY), rating(CR_HASTE_SPELL),
            rating(CR_EXPERTISE));
    }

    void LFGMgr::UpdateRaidBrowser(uint32 diff)
    {
        if (!isOptionEnabled(LFG_OPTION_ENABLE_RAID_BROWSER))
            return;

        for (uint8 team = 0; team < 2; ++team)
        {
            if (m_raidBrowserUpdateTimer[team] > diff)
                m_raidBrowserUpdateTimer[team] -= diff;
            else
                m_raidBrowserUpdateTimer[team] = 0;
        }

        if (GetMSTimeDiff(GameTime::GetGameTimeMS(), GetTimeMS()) > 98ms) // prevent lagging
        {
            return;
        }

        ObjectGuid guid, groupGuid, instanceGuid;
        uint8 level, Class, race, talents[3];
        uint32 dungeonId, encounterMask;
        uint32 deletedCounter, groupCounter, playerCounter;
        std::string emptyComment;

        for (uint8 team = 0; team < 2; ++team)
        {
            if (m_raidBrowserLastUpdatedDungeonId[team] == 0) // new loop
            {
                if (m_raidBrowserUpdateTimer[team] > 0) // allowed only with some time interval
                    continue;
                else // reset timer
                    m_raidBrowserUpdateTimer[team] = 5000;
            }

            RBUsedDungeonsSet::const_iterator neitr, titr;
            for (neitr = RBUsedDungeonsStore[team].begin(); neitr != RBUsedDungeonsStore[team].end(); )
            {
                titr = neitr++;
                dungeonId = (*titr);

                // go to next dungeon than previously (one dungeon updated in one LFGMgr::UpdateRaidBrowser)
                if (dungeonId <= m_raidBrowserLastUpdatedDungeonId[team])
                    continue;
                m_raidBrowserLastUpdatedDungeonId[team] = dungeonId;

                RBEntryInfoMap& entryInfoMap = RaidBrowserStore[team][dungeonId];
                LFGDungeonData const* dungeonData = GetLFGDungeon(dungeonId); // checked if exists before inserting to the container
                RBInternalInfoMap& currInternalInfoMap = RBInternalInfoStoreCurr[team][dungeonId];
                for (RBEntryInfoMap::const_iterator sitr = entryInfoMap.begin(); sitr != entryInfoMap.end(); ++sitr)
                {
                    guid = sitr->first;
                    groupGuid.Clear();
                    Player* p = ObjectAccessor::FindConnectedPlayer(guid);
                    ASSERT(p);
                    if (sitr->second.roles == PLAYER_ROLE_LEADER)
                    {
                        ASSERT(p->GetGroup());
                        groupGuid = p->GetGroup()->GetGUID();
                    }
                    encounterMask = 0;
                    instanceGuid.Clear();
                    if (InstancePlayerBind* bind = sInstanceSaveMgr->PlayerGetBoundInstance(guid, dungeonData->map, dungeonData->difficulty))
                        if (bind->perm)
                        {
                            instanceGuid = ObjectGuid::Create<HighGuid::Instance>(bind->save->GetInstanceId());
                            encounterMask = bind->save->GetCompletedEncounterMask();
                        }

                    currInternalInfoMap[sitr->first] = BuildRBInternalInfo(p, sitr->second.comment, groupGuid,
                        !groupGuid.IsEmpty(), sitr->second.roles, encounterMask, instanceGuid);

                    if (!groupGuid)
                        continue;
                    for (Group::member_citerator mitr = p->GetGroup()->GetMemberSlots().begin(); mitr != p->GetGroup()->GetMemberSlots().end(); ++mitr)
                    {
                        if (mitr->guid == sitr->first) // leader already added
                            continue;

                        if (Player* member = ObjectAccessor::FindConnectedPlayer(mitr->guid))
                        {
                            currInternalInfoMap[mitr->guid] =
                                BuildRBInternalInfo(member, emptyComment, groupGuid, false, 0);
                            continue;
                        }

                        // offline: cached level/class/race, other stats are kept from when last seen online
                        level = 1;
                        Class = 0;
                        race = 0;
                        talents[0] = 0;
                        talents[1] = 0;
                        talents[2] = 0;
                        if (CharacterCacheEntry const* gpd = sCharacterCache->GetCharacterCacheByGuid(mitr->guid))
                        {
                            level = gpd->Level;
                            Class = gpd->Class;
                            race = gpd->Race;
                        }
                        currInternalInfoMap[mitr->guid] = RBInternalInfo(mitr->guid, emptyComment, false, groupGuid,
                            0, 0, ObjectGuid::Empty, 0, level, Class, race, 0.0f,
                            talents, 0, 0, 0, 0,
                            0, 0, 0, 0, 0,
                            0, 0, 0, 0, 0,
                            0, 0, 0, 0, 0);
                    }
                }

                _rbCopy.clear();
                _rbCopy = currInternalInfoMap; // will be saved as prev at the end

                RBInternalInfoMap& prevInternalInfoMap = RBInternalInfoStorePrev[team][dungeonId];

                // offline players keep their previous stats (itemLevel, talents, area, etc.)
                for (auto const& [prevGuid, prevInfo] : prevInternalInfoMap)
                {
                    RBInternalInfoMap::iterator currItr = _rbCopy.find(prevGuid);
                    if (currItr != _rbCopy.end() && !currItr->second._online)
                        currItr->second.CopyStats(prevInfo);
                }

                // The client frees a group's linked players when the group is removed, but removing a grouped
                // player on its own leaves a dangling entry in the group's member list. So grouped players are
                // never removed individually: a group that lost a member or changed leader is dropped and
                // re-sent with all of its members.
                _rbPrevGroups.clear();
                _rbDroppedGroups.clear();
                for (auto const& [prevGuid, prevInfo] : prevInternalInfoMap)
                {
                    if (!prevInfo.groupGuid)
                        continue;

                    if (prevInfo.isGroupLeader)
                        _rbPrevGroups.insert(prevInfo.groupGuid);

                    RBInternalInfoMap::const_iterator currItr = _rbCopy.find(prevGuid);
                    bool unchanged = currItr != _rbCopy.end() && currItr->second.groupGuid == prevInfo.groupGuid
                        && currItr->second.isGroupLeader == prevInfo.isGroupLeader;
                    if (!unchanged)
                        _rbDroppedGroups.insert(prevInfo.groupGuid);
                }

                // compare prev with curr to build difference packet
                deletedCounter = 0;
                groupCounter = 0;
                playerCounter = 0;
                _rbBufferDeleted.clear();
                _rbBufferGroups.clear();
                _rbBufferPlayers.clear();

                for (ObjectGuid const& droppedGroup : _rbDroppedGroups)
                {
                    ++deletedCounter;
                    _rbBufferDeleted << droppedGroup;
                }

                for (auto const& [prevGuid, prevInfo] : prevInternalInfoMap)
                {
                    if (!prevInfo.groupGuid && !_rbCopy.contains(prevGuid))
                    {
                        ++deletedCounter;
                        _rbBufferDeleted << prevGuid;
                    }
                }

                for (auto const& [currGuid, currInfo] : _rbCopy)
                {
                    if (!currInfo.isGroupLeader)
                        continue;

                    bool sendGroup = !_rbPrevGroups.contains(currInfo.groupGuid)
                        || _rbDroppedGroups.contains(currInfo.groupGuid);
                    if (!sendGroup)
                    {
                        RBInternalInfoMap::const_iterator prevItr = prevInternalInfoMap.find(currGuid);
                        sendGroup = prevItr == prevInternalInfoMap.end() || prevItr->second.comment != currInfo.comment
                            || prevItr->second.encounterMask != currInfo.encounterMask
                            || prevItr->second.instanceGuid != currInfo.instanceGuid;
                    }

                    if (sendGroup)
                    {
                        ++groupCounter;
                        RBPacketAppendGroup(currInfo, _rbBufferGroups);
                    }
                }

                for (auto const& [currGuid, currInfo] : _rbCopy)
                {
                    RBInternalInfoMap::const_iterator prevItr = prevInternalInfoMap.find(currGuid);
                    // new, freed together with its previous group, in a group re-sent without members, or changed
                    bool sendPlayer = prevItr == prevInternalInfoMap.end()
                        || (prevItr->second.groupGuid && _rbDroppedGroups.contains(prevItr->second.groupGuid))
                        || (currInfo.groupGuid && _rbDroppedGroups.contains(currInfo.groupGuid))
                        || !prevItr->second.PlayerSameAs(currInfo);

                    if (sendPlayer)
                    {
                        ++playerCounter;
                        RBPacketAppendPlayer(currInfo, _rbBufferPlayers);
                    }
                }

                WorldPacket differencePacket(SMSG_UPDATE_LFG_LIST, 1000);
                RBPacketBuildDifference(differencePacket, dungeonId, deletedCounter, _rbBufferDeleted, groupCounter, _rbBufferGroups, playerCounter, _rbBufferPlayers);
                WorldPacket fullPacket(SMSG_UPDATE_LFG_LIST, 1000);
                RBPacketBuildFull(fullPacket, dungeonId, _rbCopy);

                RBCacheStore[team][dungeonId] = fullPacket;
                prevInternalInfoMap = _rbCopy;
                currInternalInfoMap.clear();

                if (entryInfoMap.empty())
                    RBUsedDungeonsStore[team].erase(titr);

                // send difference packet to browsing players
                for (RBSearchersMap::const_iterator sitr = RBSearchersStore[team].begin(); sitr != RBSearchersStore[team].end(); ++sitr)
                    if (sitr->second == dungeonId)
                        if (Player* p = ObjectAccessor::FindConnectedPlayer(sitr->first))
                            p->SendDirectMessage(&differencePacket);

                break; // one dungeon updated in one LFGMgr::UpdateRaidBrowser
            }

            // already updated all in this time interval
            if (neitr == RBUsedDungeonsStore[team].end())
                m_raidBrowserLastUpdatedDungeonId[team] = 0;
        }
    }

    void LFGMgr::RBPacketAppendGroup(RBInternalInfo const& info, ByteBuffer& buffer)
    {
        buffer << info.groupGuid;
        uint32 flags = LFG_UPDATE_FLAG_COMMENT | LFG_UPDATE_FLAG_ROLES | LFG_UPDATE_FLAG_BINDED;
        buffer << (uint32)flags;
        if (flags & LFG_UPDATE_FLAG_COMMENT)
            buffer << info.comment;
        if (flags & LFG_UPDATE_FLAG_ROLES)
            for (uint8 j = 0; j < 3; ++j)
                buffer << (uint8)0;
        if (!(flags & LFG_UPDATE_FLAG_BINDED))
            return;
        buffer << info.instanceGuid;
        buffer << (uint32)info.encounterMask;
    }

    void LFGMgr::RBPacketAppendPlayer(RBInternalInfo const& info, ByteBuffer& buffer)
    {
        buffer << info.guid;
        uint32 flags = LFG_UPDATE_FLAG_CHARACTERINFO | LFG_UPDATE_FLAG_ROLES | LFG_UPDATE_FLAG_COMMENT
            | LFG_UPDATE_FLAG_AREA | (info.groupGuid ? LFG_UPDATE_FLAG_GROUPGUID : LFG_UPDATE_FLAG_BINDED)
            | (info.isGroupLeader ? LFG_UPDATE_FLAG_GROUPLEADER : 0);
        buffer << (uint32)flags;

        if (flags & LFG_UPDATE_FLAG_CHARACTERINFO)
        {
            buffer << (uint8)info._level;
            buffer << (uint8)info._class;
            buffer << (uint8)info._race;
            buffer << (uint8)info._talents0;
            buffer << (uint8)info._talents1;
            buffer << (uint8)info._talents2;
            buffer << (uint32)info._armor;
            buffer << (uint32)info._spellDamage;
            buffer << (uint32)info._spellHeal;
            buffer << (uint32)info._critRatingMelee;
            buffer << (uint32)info._critRatingRanged;
            buffer << (uint32)info._critRatingSpell;
            buffer << (float)info._mp5;
            buffer << (float)info._mp5combat;
            buffer << (uint32)info._attackPower;
            buffer << (uint32)info._agility;
            buffer << (uint32)info._health;
            buffer << (uint32)info._mana;
            buffer << uint32(0); // gear rating, Blizzard's formula is unknown
            buffer << (float)info._avgItemLevel;
            buffer << (uint32)info._defenseRating;
            buffer << (uint32)info._dodgeRating;
            buffer << (uint32)info._blockRating;
            buffer << (uint32)info._parryRating;
            buffer << (uint32)info._hasteRating;
            buffer << (uint32)info._expertiseRating;
        }

        if (flags & LFG_UPDATE_FLAG_COMMENT)
            buffer << (info.groupGuid ? std::string("") : info.comment);
        if (flags & LFG_UPDATE_FLAG_GROUPLEADER)
            buffer << (uint8)1; // isLFM
        if (flags & LFG_UPDATE_FLAG_GROUPGUID)
            buffer << info.groupGuid;
        if (flags & LFG_UPDATE_FLAG_ROLES)
            buffer << (uint8)(info.groupGuid ? (info.isGroupLeader ? PLAYER_ROLE_LEADER : 0) : info.roles);
        if (flags & LFG_UPDATE_FLAG_AREA)
            buffer << (uint32)info._area;
        if (flags & LFG_UPDATE_FLAG_STATUS)
            buffer << (uint8)0;
        if (!(flags & LFG_UPDATE_FLAG_BINDED))
            return;
        buffer << info.instanceGuid;
        buffer << (uint32)info.encounterMask;
    }

    void LFGMgr::RBPacketBuildDifference(WorldPacket& differencePacket, uint32 dungeonId, uint32 deletedCounter, ByteBuffer const& bufferDeleted, uint32 groupCounter, ByteBuffer const& bufferGroups, uint32 playerCounter, ByteBuffer const& bufferPlayers)
    {
        differencePacket << (uint32)LFG_TYPE_RAID;
        differencePacket << (uint32)dungeonId;
        differencePacket << (uint8)1;
        differencePacket << (uint32)deletedCounter;
        differencePacket.append(bufferDeleted);
        differencePacket << (uint32)groupCounter;
        differencePacket << (uint32)0;
        differencePacket.append(bufferGroups);
        differencePacket << (uint32)playerCounter;
        differencePacket << (uint32)0;
        differencePacket.append(bufferPlayers);
    }

    void LFGMgr::RBPacketBuildFull(WorldPacket& fullPacket, uint32 dungeonId, RBInternalInfoMap const& infoMap)
    {
        fullPacket << (uint32)LFG_TYPE_RAID;
        fullPacket << (uint32)dungeonId;
        fullPacket << (uint8)0;
        uint32 groupCounter = 0, playerCounter = 0;
        ByteBuffer bufferGroups, bufferPlayers;
        for (RBInternalInfoMap::const_iterator itr = infoMap.begin(); itr != infoMap.end(); ++itr)
        {
            if (itr->second.isGroupLeader)
            {
                ++groupCounter;
                RBPacketAppendGroup(itr->second, bufferGroups);
            }
            ++playerCounter;
            RBPacketAppendPlayer(itr->second, bufferPlayers);
        }
        fullPacket << (uint32)groupCounter;
        fullPacket << (uint32)0;
        fullPacket.append(bufferGroups);
        fullPacket << (uint32)playerCounter;
        fullPacket << (uint32)0;
        fullPacket.append(bufferPlayers);
    }

    // pussywizard:
    void LFGMgr::LeaveAllLfgQueues(ObjectGuid guid, bool allowgroup, ObjectGuid groupguid)
    {
        ObjectGuid pguid, gguid;
        if (guid.IsGroup())
            gguid = guid;
        else if (groupguid && groupguid.IsGroup())
        {
            pguid = guid;
            gguid = groupguid;
        }
        else
        {
            pguid = guid;
            gguid = GetGroup(guid);
        }
        if (!allowgroup)
            gguid.Clear();

        if (pguid)
            for (lfg::LfgQueueContainer::iterator itr = QueuesStore.begin(); itr != QueuesStore.end(); ++itr)
                itr->second.RemoveFromQueue(pguid);
        if (gguid)
            for (lfg::LfgQueueContainer::iterator itr = QueuesStore.begin(); itr != QueuesStore.end(); ++itr)
                itr->second.RemoveFromQueue(gguid);

        if (pguid && !gguid)
        {
            if (GetState(pguid) == LFG_STATE_QUEUED)
            {
                SendLfgUpdatePlayer(pguid, LfgUpdateData(LFG_UPDATETYPE_REMOVED_FROM_QUEUE));
                SetState(pguid, LFG_STATE_NONE);
            }
        }
        if (gguid)
        {
            if (GetState(gguid) == LFG_STATE_QUEUED)
            {
                LfgState newState = GetLeaveQueueGroupState(this, gguid);
                SetState(gguid, newState);
                LfgGuidSet const& players = GetPlayers(gguid);
                for (LfgGuidSet::const_iterator it = players.begin(); it != players.end(); ++it)
                {
                    SetState(*it, newState);
                    SendLfgGroupUpdate(*it, LfgUpdateData(LFG_UPDATETYPE_REMOVED_FROM_QUEUE));
                }
            }
        }
    }

    /**
       Fails the role checks still unanswered at the given time: like any other failed role check, every member gets the
       missing role update and the role check failed party update, and the leader the join result

       @param[in]     currTime Current time, in seconds (GameTime::GetGameTime)
    */
    void LFGMgr::RemoveObsoleteRoleChecks(time_t currTime)
    {
        for (LfgRoleCheckContainer::iterator it = RoleChecksStore.begin(); it != RoleChecksStore.end();)
        {
            LfgRoleCheckContainer::iterator itRoleCheck = it++;
            LfgRoleCheck& roleCheck = itRoleCheck->second;
            if (currTime < roleCheck.cancelTime)
                continue;

            roleCheck.state = LFG_ROLECHECK_MISSING_ROLE;

            for (auto const& [guid, roles] : roleCheck.roles)
            {
                RestoreState(guid, "Remove Obsolete RoleCheck");
                SendLfgRoleCheckUpdate(guid, roleCheck, false);
                if (guid == roleCheck.leader)
                    SendLfgJoinResult(guid, LfgJoinResultData(LFG_JOIN_FAILED, LFG_ROLECHECK_MISSING_ROLE));

                SendLfgGroupUpdate(guid, LfgUpdateData(LFG_UPDATETYPE_ROLECHECK_FAILED));
            }

            RestoreState(itRoleCheck->first, "Remove Obsolete RoleCheck");
            RoleChecksStore.erase(itRoleCheck);
        }
    }

    /**
       Begin the role check of a group joining the queue: no member has picked a role yet, then the leader's roles make
       its first update.

       @param[in]     gguid Group guid
       @param[in]     leader Group leader guid
       @param[in]     roles Leader selected roles
       @param[in]     members Online group members, the leader included
       @param[in]     dungeons Dungeons the group joins (expanded random dungeons)
       @param[in]     rDungeonId Random dungeon id, 0 if none
    */
    void LFGMgr::BeginRoleCheck(ObjectGuid gguid, ObjectGuid leader, uint8 roles, LfgGuidSet const& members,
        LfgDungeonSet const& dungeons, uint32 rDungeonId)
    {
        LfgRoleCheck& roleCheck = RoleChecksStore[gguid];
        roleCheck.roles.clear(); // pussywizard: NEW rolecheck, not old one with trash data >_>
        roleCheck.cancelTime = time_t(GameTime::GetGameTime().count()) + LFG_TIME_ROLECHECK;
        roleCheck.state = LFG_ROLECHECK_DEFAULT;               // UpdateRoleCheck begins it with the leader's roles
        roleCheck.leader = leader;
        roleCheck.dungeons = dungeons;
        roleCheck.rDungeonId = rDungeonId;
        for (ObjectGuid const& member : members)
            roleCheck.roles[member] = PLAYER_ROLE_NONE;

        UpdateRoleCheck(gguid, leader, roles);
    }

    /**
       Update the Role check info with the player selected role.

       @param[in]     grp Group guid to update rolecheck
       @param[in]     guid Player guid (0 = rolecheck failed)
       @param[in]     roles Player selected roles
    */
    void LFGMgr::UpdateRoleCheck(ObjectGuid gguid, ObjectGuid guid /* = 0 */, uint8 roles /* = PLAYER_ROLE_NONE */)
    {
        if (!gguid)
            return;

        LfgRoleCheckContainer::iterator itRoleCheck = RoleChecksStore.find(gguid);
        if (itRoleCheck == RoleChecksStore.end())
            return;

        LfgRoleCheck& roleCheck = itRoleCheck->second;
        // The first update, from BeginRoleCheck, carries the leader's roles
        bool firstUpdate = roleCheck.state == LFG_ROLECHECK_DEFAULT;

        if (Player* player = guid ? ObjectAccessor::FindConnectedPlayer(guid) : nullptr)
            roles = FilterClassRoles(player, roles);

        if (!guid)
            roleCheck.state = LFG_ROLECHECK_ABORTED;
        else if (roles < PLAYER_ROLE_TANK)                            // Player selected no role.
            roleCheck.state = LFG_ROLECHECK_NO_ROLE;
        else
        {
            roleCheck.roles[guid] = roles;
            roleCheck.state = LFG_ROLECHECK_INITIALITING;

            // Check if all players have selected a role
            LfgRolesMap::const_iterator itRoles = roleCheck.roles.begin();
            while (itRoles != roleCheck.roles.end() && itRoles->second != PLAYER_ROLE_NONE)
                ++itRoles;

            if (itRoles == roleCheck.roles.end())
            {
                // CheckGroupRoles takes roles away, check a copy
                LfgRolesMap checkRoles = roleCheck.roles;
                roleCheck.state = CheckGroupRoles(checkRoles) ? LFG_ROLECHECK_FINISHED : LFG_ROLECHECK_WRONG_ROLES;
            }
        }

        LfgDungeonSet dungeons;
        if (roleCheck.rDungeonId)
            dungeons.insert(roleCheck.rDungeonId);
        else
            dungeons = roleCheck.dungeons;

        // The client announces the role check (chat line and sound) and shows the roles picked so far for every update
        // flagged as its beginning: flag only the first one, and send no role chosen for the pick that update shows
        bool beginning = firstUpdate && roleCheck.state == LFG_ROLECHECK_INITIALITING;
        bool sendRoleChosen = guid && !beginning;

        LfgJoinResultData joinData = LfgJoinResultData(LFG_JOIN_FAILED, roleCheck.state);
        for (LfgRolesMap::const_iterator it = roleCheck.roles.begin(); it != roleCheck.roles.end(); ++it)
        {
            ObjectGuid pguid = it->first;

            if (sendRoleChosen)
                SendLfgRoleChosen(pguid, guid, roles);

            SendLfgRoleCheckUpdate(pguid, roleCheck, beginning);
            switch (roleCheck.state)
            {
                case LFG_ROLECHECK_INITIALITING:
                    continue;
                case LFG_ROLECHECK_FINISHED:
                    SetState(pguid, LFG_STATE_QUEUED);
                    SetRoles(pguid, it->second);
                    SendLfgGroupUpdate(pguid,
                        LfgUpdateData(LFG_UPDATETYPE_ADDED_TO_QUEUE, dungeons, GetComment(pguid)));
                    break;
                default:
                    if (roleCheck.leader == pguid)
                        SendLfgJoinResult(pguid, joinData);

                    SendLfgGroupUpdate(pguid, LfgUpdateData(LFG_UPDATETYPE_ROLECHECK_FAILED));
                    RestoreState(pguid, "Rolecheck Failed");
                    break;
            }
        }

        if (roleCheck.state == LFG_ROLECHECK_FINISHED)
        {
            SetState(gguid, LFG_STATE_QUEUED);
            LFGQueue& queue = GetQueue(gguid);
            queue.AddQueueData(gguid, time_t(GameTime::GetGameTime().count()), roleCheck.dungeons, roleCheck.roles);
            RoleChecksStore.erase(itRoleCheck);
        }
        else if (roleCheck.state != LFG_ROLECHECK_INITIALITING)
        {
            RestoreState(gguid, "Rolecheck Failed");
            RoleChecksStore.erase(itRoleCheck);
        }
    }

    /**
       Given a list of dungeons remove the dungeons players have restrictions.

       @param[in, out] dungeons Dungeons to check restrictions
       @param[in]     players Set of players to check their dungeon restrictions
       @param[out]    lockMap Map of players Lock status info of given dungeons (Empty if dungeons is not empty)
       @param[in]     randomDungeonId Random dungeon ID (0 for non-random selections), used to filter disabled maps
    */
    void LFGMgr::GetCompatibleDungeons(LfgDungeonSet& dungeons, LfgGuidSet const& players, LfgLockPartyMap& lockMap, uint32 randomDungeonId)
    {
        lockMap.clear();
        for (LfgGuidSet::const_iterator it = players.begin(); it != players.end() && !dungeons.empty(); ++it)
        {
            ObjectGuid guid = (*it);
            LfgLockMap const& cachedLockMap = GetLockedDungeons(guid);
            for (LfgLockMap::const_iterator it2 = cachedLockMap.begin(); it2 != cachedLockMap.end() && !dungeons.empty(); ++it2)
            {
                uint32 dungeonId = (it2->first & 0x00FFFFFF); // Compare dungeon ids

                LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId);

                uint8 difficultyFlag = (randomDungeonId == RANDOM_DUNGEON_NORMAL_TBC || randomDungeonId == RANDOM_DUNGEON_NORMAL_WOTLK) ? 0 : 1;

                if (dungeon && !IsDungeonDisabled(dungeon->map, (Difficulty)difficultyFlag) && it2->second == LFG_LOCKSTATUS_RAID_LOCKED && randomDungeonId && sWorld->getBoolConfig(CONFIG_LFG_ALLOW_COMPLETED))
                    continue;

                LfgDungeonSet::iterator itDungeon = dungeons.find(dungeonId);
                if (itDungeon != dungeons.end())
                {
                    dungeons.erase(itDungeon);
                    lockMap[guid][dungeonId] = it2->second;
                }
            }
        }
        if (!dungeons.empty())
            lockMap.clear();
    }

    uint8 LFGMgr::CheckGroupRoles(LfgRolesMap& groles)
    {
        if (groles.empty())
            return 0;

        uint8 damage = 0;
        uint8 tank = 0;
        uint8 healer = 0;

        for (LfgRolesMap::iterator it = groles.begin(); it != groles.end(); ++it)
        {
            uint8 const role = it->second & ~PLAYER_ROLE_LEADER;
            if (role == PLAYER_ROLE_NONE)
                return 0;

            if (role & PLAYER_ROLE_DAMAGE)
            {
                if (role != PLAYER_ROLE_DAMAGE)
                {
                    it->second -= PLAYER_ROLE_DAMAGE;
                    if (uint8 x = CheckGroupRoles(groles))
                        return x;
                    it->second += PLAYER_ROLE_DAMAGE;
                }
                else if (damage == LFG_DPS_NEEDED)
                    return 0;
                else
                    damage++;
            }

            if (role & PLAYER_ROLE_HEALER)
            {
                if (role != PLAYER_ROLE_HEALER)
                {
                    it->second -= PLAYER_ROLE_HEALER;
                    if (uint8 x = CheckGroupRoles(groles))
                        return x;
                    it->second += PLAYER_ROLE_HEALER;
                }
                else if (healer == LFG_HEALERS_NEEDED)
                    return 0;
                else
                    healer++;
            }

            if (role & PLAYER_ROLE_TANK)
            {
                if (role != PLAYER_ROLE_TANK)
                {
                    it->second -= PLAYER_ROLE_TANK;
                    if (uint8 x = CheckGroupRoles(groles))
                        return x;
                    it->second += PLAYER_ROLE_TANK;
                }
                else if (tank == LFG_TANKS_NEEDED)
                    return 0;
                else
                    tank++;
            }
        }
        if ((tank + healer + damage) == uint8(groles.size()))
            return (8 * tank + 4 * healer + damage);
        return 0;
    }

    uint8 LFGMgr::FilterClassRoles(Player const* player, uint8 roles)
    {
        constexpr uint32 tankClasses = (1 << (CLASS_WARRIOR - 1)) | (1 << (CLASS_PALADIN - 1))
            | (1 << (CLASS_DEATH_KNIGHT - 1)) | (1 << (CLASS_DRUID - 1));
        constexpr uint32 healerClasses = (1 << (CLASS_PALADIN - 1)) | (1 << (CLASS_PRIEST - 1))
            | (1 << (CLASS_SHAMAN - 1)) | (1 << (CLASS_DRUID - 1));

        roles &= PLAYER_ROLE_LEADER | PLAYER_ROLE_TANK | PLAYER_ROLE_HEALER | PLAYER_ROLE_DAMAGE;
        if (!(player->getClassMask() & tankClasses))
            roles &= ~PLAYER_ROLE_TANK;

        if (!(player->getClassMask() & healerClasses))
            roles &= ~PLAYER_ROLE_HEALER;

        return roles;
    }

    /**
       Makes a new group given a proposal
       @param[in]     proposal Proposal to get info from
    */
    void LFGMgr::MakeNewGroup(LfgProposal const& proposal)
    {
        LfgGuidList players;
        GuidUnorderedSet playersToTeleport;

        // Sort players by role, leader first, then tank, healer and dps
        std::vector<ObjectGuid> tanks, healers, dps;

        if (proposal.leader && proposal.players.contains(proposal.leader))
            players.push_back(proposal.leader);

        for (auto const& [guid, player] : proposal.players)
        {
            if (proposal.isNew || GetGroup(guid) != proposal.group)
                playersToTeleport.insert(guid);

            if (guid == proposal.leader)
                continue;

            if (player.role & lfg::PLAYER_ROLE_TANK)
                tanks.push_back(guid);
            else if (player.role & lfg::PLAYER_ROLE_HEALER)
                healers.push_back(guid);
            else
                dps.push_back(guid);
        }

        players.insert(players.end(), tanks.begin(), tanks.end());
        players.insert(players.end(), healers.begin(), healers.end());
        players.insert(players.end(), dps.begin(), dps.end());

        // Set the dungeon difficulty
        LFGDungeonData const* dungeon = GetLFGDungeon(proposal.dungeonId);
        ASSERT(dungeon);

        bool isPremadeGroup = false;
        Group* grp = proposal.group ? sGroupMgr->GetGroupByGUID(proposal.group.GetCounter()) : nullptr;
        if (!grp)
        {
            ObjectGuid groupGUID;
            for (ObjectGuid const& guid : players)
            {
                if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
                {
                    Group* group = player->GetGroup();
                    if (!group || (groupGUID && groupGUID != group->GetGUID()))
                    {
                        isPremadeGroup = false;
                        break;
                    }

                    groupGUID = group->GetGUID();
                    isPremadeGroup = true;
                }
            }
        }

        ObjectGuid oldGroupGUID;
        bool hasRandomLfgMember = proposal.group.IsEmpty();
        for (LfgGuidList::const_iterator it = players.begin(); it != players.end(); ++it)
        {
            ObjectGuid pguid = (*it);
            Player* player = ObjectAccessor::FindConnectedPlayer(pguid);
            if (!player)
                continue;

            Group* group = player->GetGroup();
            if (isPremadeGroup && !grp)
            {
                oldGroupGUID = group->GetGUID();
                grp = group;
                grp->ConvertToLFG(false);
                SetState(grp->GetGUID(), LFG_STATE_PROPOSAL);
            }

            if (auto const proposalPlayer = proposal.players.find(pguid); proposalPlayer != proposal.players.end())
            {
                if (!hasRandomLfgMember && (proposalPlayer->second.group.IsEmpty() || proposalPlayer->second.group != proposal.group))
                    hasRandomLfgMember = true;
            }
            else
                hasRandomLfgMember = true;

            // Xinef: Apply Random Buff
            if (grp && !grp->IsLfgWithBuff() && hasRandomLfgMember)
            {
                if (!group || group->GetGUID() != oldGroupGUID)
                    grp->AddLfgBuffFlag();
                else
                    oldGroupGUID = group->GetGUID();
            }

            // Xinef: Store amount of random players player grouped with
            if (group)
            {
                SetRandomPlayersCount(pguid, group->GetMembersCount() >= MAXGROUPSIZE ? 0 : MAXGROUPSIZE - group->GetMembersCount());
                oldGroupGUID = group->GetGUID();
                if (group != grp)
                    group->RemoveMember(player->GetGUID());
            }
            else
                SetRandomPlayersCount(pguid, MAXGROUPSIZE - 1);

            if (!grp)
            {
                grp = new Group();
                grp->ConvertToLFG();
                grp->Create(player);
                ObjectGuid gguid = grp->GetGUID();
                SetState(gguid, LFG_STATE_PROPOSAL);
                sGroupMgr->AddGroup(grp);
                grp->SetLfgRoles(pguid, proposal.players.find(pguid)->second.role);
            }
            else if (group != grp)
            {
                if (!grp->IsFull())
                    grp->AddMember(player, proposal.players.find(pguid)->second.role);
            }
            else
            {
                grp->SetLfgRoles(pguid, proposal.players.find(pguid)->second.role);
            }
        }

        // pussywizard: crashfix, group wasn't created when iterating players (no player found by guid), proposal is deleted by the calling function
        if (!grp)
            return;

        grp->SetDungeonDifficulty(Difficulty(dungeon->difficulty));
        ObjectGuid gguid = grp->GetGUID();
        SetDungeon(gguid, dungeon->Entry());
        SetState(gguid, LFG_STATE_DUNGEON);

        _SaveToDB(gguid);

        // Select a player inside to be teleported to
        WorldLocation const* teleportLocation = nullptr;
        bool leaderTeleportIncluded = false;
        for (GroupReference* itr = grp->GetFirstMember(); itr != nullptr; itr = itr->next())
        {
            if (Player* plr = itr->GetSource())
            {
                if (grp->IsLeader(plr->GetGUID()) && playersToTeleport.find(plr->GetGUID()) != playersToTeleport.end())
                {
                    leaderTeleportIncluded = true;
                }

                if (plr->GetMapId() == uint32(dungeon->map) && !proposal.isNew)
                {
                    teleportLocation = plr;
                    break;
                }

                // Remove from battleground queues
                for (uint8 i = 0; i < PLAYER_MAX_BATTLEGROUND_QUEUES; ++i)
                {
                    if (BattlegroundQueueTypeId bgQueueTypeId = plr->GetBattlegroundQueueTypeId(i))
                    {
                        if (bgQueueTypeId != BATTLEGROUND_QUEUE_NONE)
                        {
                            plr->RemoveBattlegroundQueueId(bgQueueTypeId);
                            sBattlegroundMgr->GetBattlegroundQueue(bgQueueTypeId).RemovePlayer(plr->GetGUID(), true);
                        }
                    }
                }
            }
        }

        bool randomDungeon = false;
        std::vector<Player*> playersTeleported;
        // Teleport Player
        for (GuidUnorderedSet::const_iterator it = playersToTeleport.begin(); it != playersToTeleport.end(); ++it)
        {
            if (Player* player = ObjectAccessor::FindPlayer(*it))
            {
                if (player->GetGroup() != grp) // pussywizard: could not add because group was full
                    continue;

                // Add the cooldown spell if queued for a random dungeon
                // xinef: add aura
                bool const selectedRandomDungeon = selectedRandomLfgDungeon(player->GetGUID());
                if (selectedRandomDungeon)
                    randomDungeon = true;

                // if player is debugging, don't add dungeon cooldown
                if (ShouldApplyDungeonCooldown(selectedRandomDungeon, m_Testing,
                        player->HasAura(LFG_SPELL_DUNGEON_COOLDOWN)))
                    player->AddAura(LFG_SPELL_DUNGEON_COOLDOWN, player);

                if (player->GetMapId() == uint32(dungeon->map))
                {
                    // check instance id with leader
                    if (!leaderTeleportIncluded)
                    {
                        if (InstancePlayerBind* ilb = sInstanceSaveMgr->PlayerGetBoundInstance(grp->GetLeaderGUID(), dungeon->map, player->GetDungeonDifficulty()))
                        {
                            if (player->GetInstanceId() == ilb->save->GetInstanceId())
                            {
                                // Do not teleport if in the same map and instance as leader
                                continue;
                            }
                        }
                    }

                    // Remove bind to that map
                    sInstanceSaveMgr->PlayerUnbindInstance(player->GetGUID(), dungeon->map, player->GetDungeonDifficulty(), true);
                }
                else
                {
                    // RDF removes all binds to that map
                    if (randomDungeon)
                        sInstanceSaveMgr->PlayerUnbindInstance(player->GetGUID(), dungeon->map, player->GetDungeonDifficulty(), true);
                }

                playersTeleported.push_back(player);
            }
        }

        for (Player* player : playersTeleported)
        {
            TeleportPlayer(player, false, teleportLocation);
        }

        if (randomDungeon)
            grp->AddLfgRandomInstanceFlag();
        if (Difficulty(dungeon->difficulty) == DUNGEON_DIFFICULTY_HEROIC)
            grp->AddLfgHeroicFlag();

        // Update group info
        grp->SendUpdate();
    }

    uint32 LFGMgr::AddProposal(LfgProposal& proposal)
    {
        proposal.id = ++m_lfgProposalId;
        ProposalsStore[m_lfgProposalId] = proposal;
        return m_lfgProposalId;
    }

    /**
       Update Proposal info with player answer

       @param[in]     proposalId Proposal id to be updated
       @param[in]     guid Player guid to update answer
       @param[in]     accept Player answer
    */
    void LFGMgr::UpdateProposal(uint32 proposalId, ObjectGuid guid, bool accept)
    {
        // Check if the proposal exists
        LfgProposalContainer::iterator itProposal = ProposalsStore.find(proposalId);
        if (itProposal == ProposalsStore.end())
            return;

        LfgProposal& proposal = itProposal->second;

        // Check if proposal have the current player
        LfgProposalPlayerContainer::iterator itProposalPlayer = proposal.players.find(guid);
        if (itProposalPlayer == proposal.players.end())
            return;

        LfgProposalPlayer& player = itProposalPlayer->second;
        player.accept = LfgAnswer(accept);

        LOG_DEBUG("lfg", "LFGMgr::UpdateProposal: Player [{}] of proposal {} selected: {}", guid.ToString(), proposalId, accept);
        if (!accept)
        {
            RemoveProposal(itProposal, LFG_UPDATETYPE_PROPOSAL_DECLINED);
            return;
        }

        // check if all have answered and reorder players (leader first)
        bool allAnswered = true;
        for (LfgProposalPlayerContainer::const_iterator itPlayers = proposal.players.begin(); itPlayers != proposal.players.end(); ++itPlayers)
            if (itPlayers->second.accept != LFG_ANSWER_AGREE)   // No answer (-1) or not accepted (0)
                allAnswered = false;

        if (!m_Testing && !allAnswered)
        {
            for (LfgProposalPlayerContainer::const_iterator it = proposal.players.begin(); it != proposal.players.end(); ++it)
                SendLfgUpdateProposal(it->first, proposal);

            return;
        }

        bool sendUpdate = proposal.state != LFG_PROPOSAL_SUCCESS;
        proposal.state = LFG_PROPOSAL_SUCCESS;
        time_t joinTime = GameTime::GetGameTime().count();

        LFGQueue& queue = GetQueue(guid);
        for (LfgProposalPlayerContainer::const_iterator it = proposal.players.begin(); it != proposal.players.end(); ++it)
        {
            ObjectGuid pguid = it->first;
            ObjectGuid gguid = it->second.group;
            LfgDungeonSet const& selectedDungeons = GetSelectedDungeons(pguid);
            uint32 dungeonId = !selectedDungeons.empty() ? *selectedDungeons.begin() : proposal.dungeonId;
            int32 waitTime = -1;
            if (sendUpdate)
                SendLfgUpdateProposal(pguid, proposal);

            LfgUpdateData updateData = LfgUpdateData(LFG_UPDATETYPE_GROUP_FOUND);
            if (gguid)
            {
                waitTime = int32(joinTime - queue.GetJoinTime(gguid));
                SendLfgGroupUpdate(pguid, updateData);
            }
            else
            {
                waitTime = int32(joinTime - queue.GetJoinTime(pguid));
                SendLfgUpdatePlayer(pguid, updateData);
            }
            updateData.updateType = LFG_UPDATETYPE_REMOVED_FROM_QUEUE;
            SendLfgUpdatePlayer(pguid, updateData);
            SendLfgUpdateParty(pguid, updateData);

            // Update timers
            uint8 role = GetRoles(pguid);
            role &= ~PLAYER_ROLE_LEADER;
            switch (role)
            {
                case PLAYER_ROLE_DAMAGE:
                    queue.UpdateWaitTimeDps(waitTime, dungeonId);
                    break;
                case PLAYER_ROLE_HEALER:
                    queue.UpdateWaitTimeHealer(waitTime, dungeonId);
                    break;
                case PLAYER_ROLE_TANK:
                    queue.UpdateWaitTimeTank(waitTime, dungeonId);
                    break;
                default:
                    queue.UpdateWaitTimeAvg(waitTime, dungeonId);
                    break;
            }

            SetState(pguid, LFG_STATE_DUNGEON);
        }

        // Remove players/groups from Queue
        for (uint8 i = 0; i < 5 && proposal.queues.guids[i]; ++i)
            queue.RemoveQueueData(proposal.queues.guids[i]);

        MakeNewGroup(proposal);
        ProposalsStore.erase(itProposal);
    }

    /**
       Remove a proposal from the pool, remove the group that didn't accept (if needed) and readd the other members to the queue

       @param[in]     itProposal Iterator to the proposal to remove
       @param[in]     type Type of removal (LFG_UPDATETYPE_PROPOSAL_FAILED, LFG_UPDATETYPE_PROPOSAL_DECLINED)
    */
    void LFGMgr::RemoveProposal(LfgProposalContainer::iterator itProposal, LfgUpdateType type,
        ObjectGuid removeGroup /*= ObjectGuid::Empty*/)
    {
        LfgProposal& proposal = itProposal->second;
        proposal.state = LFG_PROPOSAL_FAILED;

        LOG_DEBUG("lfg", "LFGMgr::RemoveProposal: Proposal {}, state FAILED, UpdateType {}", itProposal->first, type);
        // Mark all people that didn't answered as no accept
        if (type == LFG_UPDATETYPE_PROPOSAL_FAILED)
            for (LfgProposalPlayerContainer::iterator it = proposal.players.begin(); it != proposal.players.end(); ++it)
                if (it->second.accept == LFG_ANSWER_PENDING)
                    it->second.accept = LFG_ANSWER_DENY;

        // Penalize declines and timeouts, including players who disconnected during the proposal.
        if (!removeGroup)
        {
            for (LfgProposalPlayerContainer::iterator it = proposal.players.begin(); it != proposal.players.end(); ++it)
                if (it->second.accept == LFG_ANSWER_DENY)
                {
                    PlayersStore[it->first].SetDeclineCooldown(
                        GameTime::GetGameTime().count() + LFG_TIME_DECLINE_COOLDOWN);
                    if (Player* plr = ObjectAccessor::FindPlayer(it->first))
                    {
                        // Do not shorten an existing random-run cooldown.
                        if (Aura* aura = plr->GetAura(LFG_SPELL_DUNGEON_COOLDOWN))
                            if (aura->GetDuration() >= LFG_TIME_DECLINE_COOLDOWN * IN_MILLISECONDS)
                                continue;

                        if (Aura* aura = plr->AddAura(LFG_SPELL_DUNGEON_COOLDOWN, plr))
                            aura->SetDuration(LFG_TIME_DECLINE_COOLDOWN * IN_MILLISECONDS);
                    }
                }
        }

        // Mark players/groups to be removed
        LfgGuidSet toRemove;
        if (removeGroup)
            toRemove.insert(removeGroup);

        for (LfgProposalPlayerContainer::iterator it = proposal.players.begin(); it != proposal.players.end(); ++it)
        {
            if (it->second.accept == LFG_ANSWER_AGREE)
                continue;

            ObjectGuid guid = it->second.group ? it->second.group : it->first;
            // Player didn't accept or still pending when no secs left
            if (it->second.accept == LFG_ANSWER_DENY || type == LFG_UPDATETYPE_PROPOSAL_FAILED)
            {
                it->second.accept = LFG_ANSWER_DENY;
                toRemove.insert(guid);
            }
        }

        // Notify players
        for (LfgProposalPlayerContainer::const_iterator it = proposal.players.begin(); it != proposal.players.end(); ++it)
        {
            ObjectGuid guid = it->first;
            ObjectGuid gguid = it->second.group ? it->second.group : guid;

            SendLfgUpdateProposal(guid, proposal);

            if (toRemove.find(gguid) != toRemove.end())         // Didn't accept or in same group that someone that didn't accept
            {
                LfgUpdateData updateData;
                if (it->second.accept == LFG_ANSWER_DENY)
                {
                    updateData.updateType = type;
                    LOG_DEBUG("lfg", "LFGMgr::RemoveProposal: [{}] didn't accept. Removing from queue and compatible cache", guid.ToString());
                }
                else
                {
                    updateData.updateType = LFG_UPDATETYPE_REMOVED_FROM_QUEUE;
                    LOG_DEBUG("lfg", "LFGMgr::RemoveProposal: [{}] in same group that someone that didn't accept. Removing from queue and compatible cache", guid.ToString());
                }

                RestoreState(guid, "Proposal Fail (didn't accepted or in group with someone that didn't accept");
                if (gguid != guid)
                {
                    RestoreState(it->second.group, "Proposal Fail (someone in group didn't accepted)");
                    SendLfgGroupUpdate(guid, updateData);
                }
                else
                    SendLfgUpdatePlayer(guid, updateData);
            }
            else
            {
                LOG_DEBUG("lfg", "LFGMgr::RemoveProposal: Readding [{}] to queue.", guid.ToString());
                SetState(guid, LFG_STATE_QUEUED);
                if (gguid != guid)
                {
                    SetState(gguid, LFG_STATE_QUEUED);
                    SendLfgGroupUpdate(guid,
                        LfgUpdateData(LFG_UPDATETYPE_ADDED_TO_QUEUE, GetSelectedDungeons(guid), GetComment(guid)));
                }
                else
                    SendLfgUpdatePlayer(guid, LfgUpdateData(LFG_UPDATETYPE_ADDED_TO_QUEUE, GetSelectedDungeons(guid), GetComment(guid)));
            }
        }

        LFGQueue& queue = GetQueue(proposal.players.begin()->first);
        // Remove players/groups from queue
        for (LfgGuidSet::const_iterator it = toRemove.begin(); it != toRemove.end(); ++it)
        {
            ObjectGuid guid = *it;
            queue.RemoveFromQueue(guid);
            proposal.queues.remove(guid);
        }

        // Readd to queue
        for (uint8 i = 0; i < 5 && proposal.queues.guids[i]; ++i)
        {
            // xinef: this will work as data is not deleted, only references to this data are cleared
            // xinef: when new proposal is created
            // xinef: successful proposal is also taken into account is similar manner
            queue.AddToQueue(proposal.queues.guids[i], true);
        }

        ProposalsStore.erase(itProposal);
    }

    /**
       Initialize a boot kick vote

       @param[in]     gguid Group the vote kicks belongs to
       @param[in]     kicker Kicker guid
       @param[in]     victim Victim guid
       @param[in]     reason Kick reason
    */
    void LFGMgr::InitBoot(ObjectGuid gguid, ObjectGuid kicker, ObjectGuid victim, std::string const& reason)
    {
        SetVoteKick(gguid, true);

        LfgPlayerBoot& boot = BootsStore[gguid];
        boot.inProgress = true;
        boot.cancelTime = time_t(GameTime::GetGameTime().count()) + LFG_TIME_BOOT;
        boot.reason = reason;
        boot.victim = victim;

        LfgGuidSet const& players = GetPlayers(gguid);

        // Set votes
        for (LfgGuidSet::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        {
            ObjectGuid guid = (*itr);
            boot.votes[guid] = LFG_ANSWER_PENDING;
        }

        boot.votes[victim] = LFG_ANSWER_DENY;                  // Victim auto vote NO
        boot.votes[kicker] = LFG_ANSWER_AGREE;                 // Kicker auto vote YES

        // Notify players
        for (LfgGuidSet::const_iterator it = players.begin(); it != players.end(); ++it)
            SendLfgBootProposalUpdate(*it, boot);
    }

    /**
       Update Boot info with player answer

       @param[in]     guid Player who has answered
       @param[in]     player answer
    */
    void LFGMgr::UpdateBoot(ObjectGuid guid, bool accept)
    {
        ObjectGuid gguid = GetGroup(guid);
        if (!gguid)
            return;

        LfgPlayerBootContainer::iterator itBoot = BootsStore.find(gguid);
        if (itBoot == BootsStore.end())
            return;

        LfgPlayerBoot& boot = itBoot->second;

        // A player who joined the group after the vote began has no vote, and nobody votes twice
        auto itVote = boot.votes.find(guid);
        if (itVote == boot.votes.end() || itVote->second != LFG_ANSWER_PENDING)
            return;

        itVote->second = LfgAnswer(accept);
        CheckBoot(gguid);
    }

    // Ends the vote once it has passed or cannot pass anymore
    void LFGMgr::CheckBoot(ObjectGuid gguid)
    {
        LfgPlayerBootContainer::iterator itBoot = BootsStore.find(gguid);
        if (itBoot == BootsStore.end())
            return;

        LfgPlayerBoot& boot = itBoot->second;
        uint8 agreeNum = 0;
        uint8 denyNum = 0;
        for (LfgAnswerContainer::const_iterator itVotes = boot.votes.begin(); itVotes != boot.votes.end(); ++itVotes)
        {
            switch (itVotes->second)
            {
                case LFG_ANSWER_PENDING:
                    break;
                case LFG_ANSWER_AGREE:
                    ++agreeNum;
                    break;
                case LFG_ANSWER_DENY:
                    ++denyNum;
                    break;
            }
        }

        // if the vote can still pass and has not passed yet do nothing
        bool const hasTarget = boot.votes.contains(boot.victim);
        if (hasTarget && agreeNum < LFG_GROUP_KICK_VOTES_NEEDED &&
            (boot.votes.size() - denyNum) >= LFG_GROUP_KICK_VOTES_NEEDED)
            return;

        // Send update info to all players
        boot.inProgress = false;
        for (LfgAnswerContainer::const_iterator itVotes = boot.votes.begin(); itVotes != boot.votes.end(); ++itVotes)
        {
            ObjectGuid pguid = itVotes->first;
            if (pguid != boot.victim)
                SendLfgBootProposalUpdate(pguid, boot);
        }

        SetVoteKick(gguid, false);
        ObjectGuid const victim = boot.victim;
        BootsStore.erase(itBoot);
        if (hasTarget && agreeNum == LFG_GROUP_KICK_VOTES_NEEDED) // Vote passed - Kick player
        {
            // Cancel an open replacement proposal without applying the decline cooldown
            if (GetState(gguid) == LFG_STATE_PROPOSAL)
            {
                for (LfgProposalContainer::iterator it = ProposalsStore.begin(); it != ProposalsStore.end(); ++it)
                {
                    if (it->second.group == gguid || it->second.players.contains(victim))
                    {
                        RemoveProposal(it, LFG_UPDATETYPE_REMOVED_FROM_QUEUE, gguid);
                        break;
                    }
                }
            }

            if (Group* group = sGroupMgr->GetGroupByGUID(gguid.GetCounter()))
                Player::RemoveFromGroup(group, victim, GROUP_REMOVEMETHOD_KICK_LFG);

            DecreaseKicksLeft(gguid);
        }
    }

    /**
       Teleports the player in or out the dungeon

       @param[in]     player Player to teleport
       @param[in]     out Teleport out (true) or in (false)
       @param[in]     fromOpcode Function called from opcode handlers? (Default false)
    */
    void LFGMgr::TeleportPlayer(Player* player, bool out, WorldLocation const* teleportLocation /*= nullptr*/)
    {
        LFGDungeonData const* dungeon = nullptr;
        Group* group = player->GetGroup();

        if (group && group->isLFGGroup())
            dungeon = GetLFGDungeon(GetDungeon(group->GetGUID()));

        if (!dungeon)
        {
            player->GetSession()->SendLfgTeleportError(uint8(LFG_TELEPORTERROR_INVALID_LOCATION));
            return;
        }

        LfgTeleportError error = LFG_TELEPORTERROR_OK;

        if (!player->IsAlive())
        {
            error = LFG_TELEPORTERROR_PLAYER_DEAD;
        }
        else if (player->Unit::IsFalling() || player->IsOnParabolicSpline() || player->HasUnitState(UNIT_STATE_JUMPING))
        {
            error = LFG_TELEPORTERROR_FALLING;
        }
        else if (player->IsMirrorTimerActive(FATIGUE_TIMER))
        {
            error = LFG_TELEPORTERROR_FATIGUE;
        }
        else if (player->GetVehicle())
        {
            error = LFG_TELEPORTERROR_IN_VEHICLE;
        }
        // GetCharm() validates the charmed unit still exists and clears a stale reference,
        // unlike GetCharmGUID(); a despawned vehicle must not permanently block the teleport.
        else if (player->GetCharm() || player->IsInCombat())
        {
            error = LFG_TELEPORTERROR_COMBAT;
        }
        else if (out && error == LFG_TELEPORTERROR_OK)
        {
            if (player->GetMapId() == uint32(dungeon->map))
                player->GetMovementMgr().TeleportToEntryPoint();

            return;
        }
        else
        {
            uint32 mapid = dungeon->map;
            float x = dungeon->x;
            float y = dungeon->y;
            float z = dungeon->z;
            float orientation = dungeon->o;

            if (teleportLocation)
            {
                teleportLocation->GetWorldLocation(mapid, x, y, z, orientation);
            }

            if (!player->GetMap()->IsDungeon() || player->GetEntryPoint().GetMapId() == MAPID_INVALID)
            {
                player->SetEntryPoint();
            }

            if (!player->GetMovementMgr().TeleportTo(mapid, x, y, z, orientation, 0, nullptr, mapid == player->GetMapId()))
            {
                error = LFG_TELEPORTERROR_INVALID_LOCATION;
            }
        }

        if (error != LFG_TELEPORTERROR_OK)
        {
            player->GetSession()->SendLfgTeleportError(uint8(error));

            LOG_DEBUG("lfg", "Player [{}] could NOT be teleported in to map [{}] (x: {}, y: {}, z: {}) Error: {}",
            player->GetName(), dungeon->map, dungeon->x, dungeon->y, dungeon->z, error);
        }
        else
        {
            LOG_DEBUG("lfg", "Player [{}] is being teleported in to map [{}] (x: {}, y: {}, z: {})",
            player->GetName(), dungeon->map, dungeon->x, dungeon->y, dungeon->z);
        }

    }

    /**
       Finish a dungeon and give reward, if any.

       @param[in]     guid Group guid
       @param[in]     dungeonId Dungeonid
    */
    void LFGMgr::FinishDungeon(ObjectGuid gguid, const uint32 dungeonId, Map const* currMap)
    {
        uint32 gDungeonId = GetDungeon(gguid);
        if (gDungeonId != dungeonId)
        {
            LOG_DEBUG("lfg", "LFGMgr::FinishDungeon: [{}] Finished dungeon {} but group queued for {}. Ignoring", gguid.ToString(), dungeonId, gDungeonId);
            return;
        }

        if (GetState(gguid) == LFG_STATE_FINISHED_DUNGEON) // Shouldn't happen. Do not reward multiple times
        {
            LOG_DEBUG("lfg", "LFGMgr::FinishDungeon: [{}] Already rewarded group. Ignoring", gguid.ToString());
            return;
        }

        // An open kick vote ends with the dungeon
        if (auto itBoot = BootsStore.find(gguid); itBoot != BootsStore.end())
        {
            LfgPlayerBoot& boot = itBoot->second;
            boot.inProgress = false;
            for (auto const& [guid, answer] : boot.votes)
                if (guid != boot.victim)
                    SendLfgBootProposalUpdate(guid, boot);

            SetVoteKick(gguid, false);
            BootsStore.erase(itBoot);
        }

        SetState(gguid, LFG_STATE_FINISHED_DUNGEON);
        _SaveToDB(gguid); // pussywizard

        LfgGuidSet const& players = GetPlayers(gguid);
        for (LfgGuidSet::const_iterator it = players.begin(); it != players.end(); ++it)
        {
            ObjectGuid guid = (*it);
            if (GetState(guid) == LFG_STATE_FINISHED_DUNGEON)
            {
                LOG_DEBUG("lfg", "LFGMgr::FinishDungeon: [{}] Already rewarded player. Ignoring", guid.ToString());
                continue;
            }

            uint32 rDungeonId = 0;
            LfgDungeonSet const& dungeons = GetSelectedDungeons(guid);
            if (!dungeons.empty())
                rDungeonId = (*dungeons.begin());

            SetState(guid, LFG_STATE_FINISHED_DUNGEON);

            // Give rewards only if its a random dungeon
            LFGDungeonData const* dungeon = GetLFGDungeon(rDungeonId);

            if (!dungeon || (dungeon->type != LFG_TYPE_RANDOM && !dungeon->seasonal))
            {
                LOG_DEBUG("lfg", "LFGMgr::FinishDungeon: [{}] dungeon {} is not random or seasonal", guid.ToString(), rDungeonId);
                continue;
            }

            // Record dungeon cooldown for this player (the actual dungeon completed, not the random entry)
            AddDungeonCooldown(guid, dungeonId);

            Player* player = ObjectAccessor::FindPlayer(guid);
            if (!player || player->FindMap() != currMap) // pussywizard: currMap - multithreading crash if on other map (map id check is not enough, binding system is not reliable)
            {
                LOG_DEBUG("lfg", "LFGMgr::FinishDungeon: [{}] not found in world", guid.ToString());
                continue;
            }

            LFGDungeonData const* dungeonDone = GetLFGDungeon(dungeonId);
            uint32 mapId = dungeonDone ? uint32(dungeonDone->map) : 0;

            if (player->GetMapId() != mapId)
            {
                LOG_DEBUG("lfg", "LFGMgr::FinishDungeon: [{}] is in map {} and should be in {} to get reward", guid.ToString(), player->GetMapId(), mapId);
                continue;
            }

            // Remove Dungeon Finder Cooldown if still exists
            if (player->HasAura(LFG_SPELL_DUNGEON_COOLDOWN))
            {
                player->RemoveAurasDueToSpell(LFG_SPELL_DUNGEON_COOLDOWN);
            }

            // Xinef: Update achievements, set correct amount of randomly grouped players
            if (dungeon->difficulty == DUNGEON_DIFFICULTY_HEROIC)
                if (uint8 count = GetRandomPlayersCount(player->GetGUID()))
                    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_USE_LFD_TO_GROUP_WITH_PLAYERS, count);

            LfgReward const* reward = GetRandomDungeonReward(rDungeonId, player->GetLevel());
            if (!reward)
                continue;

            // CAIS full restriction: grant no dungeon reward and leave the daily available for later
            if (player->HasPlayerFlag(PLAYER_FLAGS_NO_PLAY_TIME))
                continue;

            bool done = false;
            Quest const* quest = sObjectMgr->GetQuestTemplate(reward->firstQuest);
            if (!quest)
                continue;

            // if we can take the quest, means that we haven't done this kind of "run", IE: First Heroic Random of Day.
            if (!player->CanRewardQuest(quest, false))
            {
                done = true;
                quest = sObjectMgr->GetQuestTemplate(reward->otherQuest);
                if (!quest)
                    continue;
            }

            LfgPlayerRewardData data(player, dungeon->Entry(), GetDungeon(gguid, false), done, quest);
            // we give reward without informing client (retail does this)
            player->RewardQuest(quest, 0, nullptr, false, true);

            // Give rewards
            LOG_DEBUG("lfg", "LFGMgr::FinishDungeon: [{}] done dungeon {}, {} previously done.", player->GetGUID().ToString(), GetDungeon(gguid), done ? " " : " not");
            player->GetSession()->SendLfgPlayerReward(data);
        }
    }

    // --------------------------------------------------------------------------//
    // Auxiliar Functions
    // --------------------------------------------------------------------------//

    /**
       Get the dungeon list that can be done given a random dungeon entry.

       @param[in]     randomdungeon Random dungeon id (if value = 0 will return all dungeons)
       @returns Set of dungeons that can be done.
    */
    LfgDungeonSet const& LFGMgr::GetDungeonsByRandom(uint32 randomdungeon)
    {
        LFGDungeonData const* dungeon = GetLFGDungeon(randomdungeon);
        uint32 group = dungeon ? dungeon->group : 0;
        return CachedDungeonMapStore[group];
    }

    /**
       Get the reward of a given random dungeon at a certain level

       @param[in]     dungeon dungeon id
       @param[in]     level Player level
       @returns Reward
    */
    LfgReward const* LFGMgr::GetRandomDungeonReward(uint32 dungeon, uint8 level)
    {
        LfgReward const* rew = nullptr;
        LfgRewardContainerBounds bounds = RewardMapStore.equal_range(dungeon & 0x00FFFFFF);
        for (LfgRewardContainer::const_iterator itr = bounds.first; itr != bounds.second; ++itr)
        {
            rew = itr->second;
            // ordered properly at loading
            if (itr->second->maxLevel >= level)
                break;
        }

        return rew;
    }

    /**
       Given a Dungeon id returns the dungeon Type

       @param[in]     dungeon dungeon id
       @returns Dungeon type
    */
    LfgType LFGMgr::GetDungeonType(uint32 dungeonId)
    {
        LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId);
        if (!dungeon)
            return LFG_TYPE_NONE;

        return LfgType(dungeon->type);
    }

    LfgState LFGMgr::GetState(ObjectGuid guid)
    {
        LfgState state;
        if (guid.IsGroup())
            state = GroupsStore[guid].GetState();
        else
            state = PlayersStore[guid].GetState();

        LOG_DEBUG("lfg", "LFGMgr::GetState: [{}] = {}", guid.ToString(), state);
        return state;
    }

    LfgState LFGMgr::GetOldState(ObjectGuid guid)
    {
        LfgState state;
        if (guid.IsGroup())
            state = GroupsStore[guid].GetOldState();
        else
            state = PlayersStore[guid].GetOldState();

        LOG_DEBUG("lfg", "LFGMgr::GetOldState: [{}] = {}", guid.ToString(), state);
        return state;
    }

    bool LFGMgr::IsVoteKickActive(ObjectGuid gguid) const
    {
        auto it = GroupsStore.find(gguid);
        bool active = it != GroupsStore.end() && it->second.IsVoteKickActive();
        LOG_DEBUG("lfg", "LFGMgr::IsVoteKickActive: [{}] = {}", gguid.ToString(), active);
        return active;
    }

    uint32 LFGMgr::GetDungeon(ObjectGuid guid, bool asId /*= true */)
    {
        uint32 dungeon = GroupsStore[guid].GetDungeon(asId);
        LOG_DEBUG("lfg", "LFGMgr::GetDungeon: [{}] asId: {} = {}", guid.ToString(), asId, dungeon);
        return dungeon;
    }

    uint32 LFGMgr::GetDungeonMapId(ObjectGuid guid)
    {
        uint32 dungeonId = GroupsStore[guid].GetDungeon(true);
        uint32 mapId = 0;
        if (dungeonId)
            if (LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId))
                mapId = dungeon->map;

        LOG_DEBUG("lfg", "LFGMgr::GetDungeonMapId: [{}] = {} (DungeonId = {})", guid.ToString(), mapId, dungeonId);
        return mapId;
    }

    uint8 LFGMgr::GetRoles(ObjectGuid guid)
    {
        uint8 roles = PlayersStore[guid].GetRoles();
        LOG_DEBUG("lfg", "LFGMgr::GetRoles: [{}] = {}", guid.ToString(), roles);
        return roles;
    }

    std::string const& LFGMgr::GetComment(ObjectGuid guid)
    {
        LOG_DEBUG("lfg", "LFGMgr::GetComment: [{}] = {}", guid.ToString(), PlayersStore[guid].GetComment());
        return PlayersStore[guid].GetComment();
    }

    LfgDungeonSet const& LFGMgr::GetSelectedDungeons(ObjectGuid guid)
    {
        LOG_DEBUG("lfg", "LFGMgr::GetSelectedDungeons: [{}]", guid.ToString());
        return PlayersStore[guid].GetSelectedDungeons();
    }

    LfgLockMap const& LFGMgr::GetLockedDungeons(ObjectGuid guid)
    {
        LOG_DEBUG("lfg", "LFGMgr::GetLockedDungeons: [{}]", guid.ToString());
        return PlayersStore[guid].GetLockedDungeons();
    }

    uint8 LFGMgr::GetKicksLeft(ObjectGuid guid)
    {
        uint8 kicks = GroupsStore[guid].GetKicksLeft();
        LOG_DEBUG("lfg", "LFGMgr::GetKicksLeft: [{}] = {}", guid.ToString(), kicks);
        return kicks;
    }

    void LFGMgr::RestoreState(ObjectGuid guid, char const*  /*debugMsg*/)
    {
        if (guid.IsGroup())
        {
            LfgGroupData& data = GroupsStore[guid];
            /*if (sLog->ShouldLog(LOG_FILTER_LFG, LOG_LEVEL_DEBUG))
            {
                std::string const& ps = GetStateString(data.GetState());
                std::string const& os = GetStateString(data.GetOldState());
                LOG_TRACE("lfg", "LFGMgr::RestoreState: Group: [{}] ({}) State: {}, oldState: {}",
                    guid.ToString(), debugMsg, ps, os);
            }*/

            data.RestoreState();
        }
        else
        {
            LfgPlayerData& data = PlayersStore[guid];
            /*if (sLog->ShouldLog(LOG_FILTER_LFG, LOG_LEVEL_DEBUG))
            {
                std::string const& ps = GetStateString(data.GetState());
                std::string const& os = GetStateString(data.GetOldState());
                LOG_TRACE("lfg", "LFGMgr::RestoreState: Player: [{}] ({}) State: {}, oldState: {}",
                    guid.ToString(), debugMsg, ps, os);
            }*/
            data.RestoreState();
        }
    }

    void LFGMgr::SetState(ObjectGuid guid, LfgState state)
    {
        if (guid.IsGroup())
        {
            LfgGroupData& data = GroupsStore[guid];
            std::string ns = GetStateString(state);
            std::string ps = GetStateString(data.GetState());
            std::string os = GetStateString(data.GetOldState());
            LOG_DEBUG("lfg", "LFGMgr::SetState: Group: [{}] newState: {}, previous: {}, oldState: {}", guid.ToString(), ns, ps, os);
            data.SetState(state);
        }
        else
        {
            LfgPlayerData& data = PlayersStore[guid];
            std::string ns = GetStateString(state);
            std::string ps = GetStateString(data.GetState());
            std::string os = GetStateString(data.GetOldState());
            LOG_DEBUG("lfg", "LFGMgr::SetState: Player: [{}] newState: {}, previous: {}, oldState: {}", guid.ToString(), ns, ps, os);
            data.SetState(state);
        }
    }

    void LFGMgr::SetVoteKick(ObjectGuid gguid, bool active)
    {
        ASSERT(gguid.IsGroup());

        LfgGroupData& data = GroupsStore[gguid];
        LOG_DEBUG("lfg", "LFGMgr::SetVoteKick: Group: [{}] newState: {}, previous: {}",
            gguid.ToString(), active, data.IsVoteKickActive());
        data.SetVoteKick(active);
    }

    void LFGMgr::SetCanOverrideRBState(ObjectGuid guid, bool val)
    {
        PlayersStore[guid].SetCanOverrideRBState(val);
    }

    void LFGMgr::SetDungeon(ObjectGuid guid, uint32 dungeon)
    {
        LOG_DEBUG("lfg", "LFGMgr::SetDungeon: [{}] dungeon {}", guid.ToString(), dungeon);
        GroupsStore[guid].SetDungeon(dungeon);
    }

    void LFGMgr::SetRoles(ObjectGuid guid, uint8 roles)
    {
        LOG_DEBUG("lfg", "LFGMgr::SetRoles: [{}] roles: {}", guid.ToString(), roles);
        PlayersStore[guid].SetRoles(roles);
    }

    void LFGMgr::SetComment(ObjectGuid guid, std::string const& comment)
    {
        // The client sends up to 63 characters
        std::string cutComment = comment;
        utf8truncate(cutComment, 63);
        LOG_DEBUG("lfg", "LFGMgr::SetComment: [{}] comment: {}", guid.ToString(), cutComment);
        PlayersStore[guid].SetComment(cutComment);
    }

    void LFGMgr::LfrSetComment(Player* p, std::string comment)
    {
        uint8 teamId = p->GetTeamId();
        RBEntryInfoMap::iterator iter;
        for (RBStoreMap::iterator itr = RaidBrowserStore[teamId].begin(); itr != RaidBrowserStore[teamId].end(); ++itr)
            if ((iter = itr->second.find(p->GetGUID())) != itr->second.end())
                iter->second.comment = comment;
    }

    void LFGMgr::SetSelectedDungeons(ObjectGuid guid, LfgDungeonSet const& dungeons)
    {
        LOG_DEBUG("lfg", "LFGMgr::SetLockedDungeons: [{}]", guid.ToString());
        PlayersStore[guid].SetSelectedDungeons(dungeons);
    }

    void LFGMgr::SetLockedDungeons(ObjectGuid guid, LfgLockMap const& lock)
    {
        LOG_DEBUG("lfg", "LFGMgr::SetLockedDungeons: [{}]", guid.ToString());
        PlayersStore[guid].SetLockedDungeons(lock);
    }

    void LFGMgr::DecreaseKicksLeft(ObjectGuid guid)
    {
        LOG_DEBUG("lfg", "LFGMgr::DecreaseKicksLeft: [{}]", guid.ToString());
        GroupsStore[guid].DecreaseKicksLeft();
    }

    void LFGMgr::RemoveGroupData(ObjectGuid guid)
    {
        LOG_DEBUG("lfg", "LFGMgr::RemoveGroupData: [{}]", guid.ToString());
        BootsStore.erase(guid);
        LfgGroupDataContainer::iterator it = GroupsStore.find(guid);
        if (it == GroupsStore.end())
            return;

        LfgState state = GetState(guid);
        // If group is being formed after proposal success do nothing more
        LfgGuidSet const& players = it->second.GetPlayers();
        for (auto iterator = players.begin(); iterator != players.end(); ++iterator)
        {
            ObjectGuid objectGuid = (*iterator);
            SetGroup(*iterator, ObjectGuid::Empty);
            if (state != LFG_STATE_PROPOSAL)
            {
                SetState(*iterator, LFG_STATE_NONE);
                SendLfgGroupUpdate(objectGuid, LfgUpdateData(LFG_UPDATETYPE_REMOVED_FROM_QUEUE));
            }
        }
        GroupsStore.erase(it);
    }

    TeamId LFGMgr::GetTeam(ObjectGuid guid)
    {
        return PlayersStore[guid].GetTeam();
    }

    uint8 LFGMgr::RemovePlayerFromGroup(ObjectGuid gguid, ObjectGuid guid)
    {
        if (auto boot = BootsStore.find(gguid); boot != BootsStore.end())
        {
            boot->second.votes.erase(guid);
            CheckBoot(gguid);
        }

        return GroupsStore[gguid].RemovePlayer(guid);
    }

    void LFGMgr::AddPlayerToGroup(ObjectGuid gguid, ObjectGuid guid)
    {
        GroupsStore[gguid].AddPlayer(guid);
    }

    void LFGMgr::AddPlayerQueuedForRandomDungeonToGroup(ObjectGuid gguid, ObjectGuid guid)
    {
        LfgDungeonSet const& dungeons = GetSelectedDungeons(guid);
        if (dungeons.empty())
            return;

        uint32 dungeonId = *dungeons.begin();
        LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId);
        if (dungeon && (dungeon->type == LFG_TYPE_RANDOM))
            GroupsStore[gguid].AddRandomQueuedPlayer(guid);
    }

    void LFGMgr::SetLeader(ObjectGuid gguid, ObjectGuid leader)
    {
        GroupsStore[gguid].SetLeader(leader);
    }

    void LFGMgr::SetTeam(ObjectGuid guid, TeamId teamId)
    {
        if (sWorld->getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GROUP))
            teamId = TEAM_ALLIANCE; // @Not Sure About That TeamId is supposed to be uint8 Team = 0(@TrinityCore)

        PlayersStore[guid].SetTeam(teamId);
    }

    ObjectGuid LFGMgr::GetGroup(ObjectGuid guid)
    {
        return PlayersStore[guid].GetGroup();
    }

    void LFGMgr::SetGroup(ObjectGuid guid, ObjectGuid group)
    {
        PlayersStore[guid].SetGroup(group);
    }

    LfgGuidSet const& LFGMgr::GetPlayers(ObjectGuid guid)
    {
        return GroupsStore[guid].GetPlayers();
    }

    uint8 LFGMgr::GetPlayerCount(ObjectGuid guid)
    {
        return GroupsStore[guid].GetPlayerCount();
    }

    ObjectGuid LFGMgr::GetLeader(ObjectGuid guid)
    {
        return GroupsStore[guid].GetLeader();
    }

    void LFGMgr::SetRandomPlayersCount(ObjectGuid guid, uint8 count)
    {
        PlayersStore[guid].SetRandomPlayersCount(count);
    }

    uint8 LFGMgr::GetRandomPlayersCount(ObjectGuid guid)
    {
        return PlayersStore[guid].GetRandomPlayersCount();
    }

    bool LFGMgr::HasIgnore(ObjectGuid guid1, ObjectGuid guid2)
    {
        Player* plr1 = ObjectAccessor::FindConnectedPlayer(guid1);
        Player* plr2 = ObjectAccessor::FindConnectedPlayer(guid2);
        return plr1 && plr2 && (plr1->GetSocial()->HasIgnore(guid2) || plr2->GetSocial()->HasIgnore(guid1));
    }

    void LFGMgr::SendLfgRoleChosen(ObjectGuid guid, ObjectGuid pguid, uint8 roles)
    {
        if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
            player->GetSession()->SendLfgRoleChosen(pguid, roles);
    }

    void LFGMgr::SendLfgRoleCheckUpdate(ObjectGuid guid, LfgRoleCheck const& roleCheck, bool beginning)
    {
        if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
            player->GetSession()->SendLfgRoleCheckUpdate(roleCheck, beginning);
    }

    void LFGMgr::SendLfgUpdatePlayer(ObjectGuid guid, LfgUpdateData const& data)
    {
        if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
            player->GetSession()->SendLfgUpdatePlayer(data);
    }

    void LFGMgr::SendLfgUpdateParty(ObjectGuid guid, LfgUpdateData const& data)
    {
        if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
            player->GetSession()->SendLfgUpdateParty(data);
    }

    void LFGMgr::SendLfgJoinResult(ObjectGuid guid, LfgJoinResultData const& data)
    {
        if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
            player->GetSession()->SendLfgJoinResult(data);
    }

    void LFGMgr::SendLfgBootProposalUpdate(ObjectGuid guid, LfgPlayerBoot const& boot)
    {
        if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
            player->GetSession()->SendLfgBootProposalUpdate(boot);
    }

    void LFGMgr::SendLfgUpdateProposal(ObjectGuid guid, LfgProposal const& proposal)
    {
        if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
            player->GetSession()->SendLfgUpdateProposal(proposal);
    }

    void LFGMgr::SendLfgQueueStatus(ObjectGuid guid, LfgQueueStatusData const& data)
    {
        if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
            player->GetSession()->SendLfgQueueStatus(data);
    }

    bool LFGMgr::IsLfgGroup(ObjectGuid guid)
    {
        return guid && guid.IsGroup() && GroupsStore[guid].IsLfgGroup();
    }

    LFGQueue& LFGMgr::GetQueue(ObjectGuid guid)
    {
        uint8 queueId = 0;
        if (guid.IsGroup())
        {
            LfgGuidSet const& players = GetPlayers(guid);
            ObjectGuid pguid = players.empty() ? ObjectGuid::Empty : (*players.begin());
            if (pguid)
                queueId = GetTeam(pguid);
            else
                queueId = GetTeam(GetLeader(guid));
        }
        else
            queueId = GetTeam(guid);
        return QueuesStore[queueId];
    }

    bool LFGMgr::AllQueued(Lfg5Guids const& check)
    {
        bool ok = true;

        if (check.empty())
            return false;

        for (uint8 i = 0; i < 5 && check.guids[i]; ++i)
        {
            ObjectGuid guid = check.guids[i];
            if (GetState(guid) != LFG_STATE_QUEUED)
            {
                LFGQueue& queue = GetQueue(guid);
                queue.RemoveFromQueue(guid);
                ok = false;
            }
        }

        return ok;
    }

    // Only for debugging purposes
    void LFGMgr::Clean()
    {
        QueuesStore.clear();
    }

    bool LFGMgr::isOptionEnabled(uint32 option)
    {
        return m_options & option;
    }

    uint32 LFGMgr::GetOptions()
    {
        return m_options;
    }

    void LFGMgr::SetOptions(uint32 options)
    {
        m_options = options;
    }

    LfgUpdateData LFGMgr::GetLfgStatus(ObjectGuid guid)
    {
        LfgPlayerData const& playerData = PlayersStore[guid];
        LfgState state = playerData.GetState();
        switch (state)
        {
            case LFG_STATE_ROLECHECK:
            case LFG_STATE_QUEUED:
            case LFG_STATE_PROPOSAL:
                return LfgUpdateData(LFG_UPDATETYPE_UPDATE_STATUS, state, playerData.GetSelectedDungeons(),
                    playerData.GetComment());
            case LFG_STATE_RAIDBROWSER:
            {
                LfgDungeonSet dungeons;
                std::string comment;
                bool hasComment = false;
                for (uint8 team = 0; team < 2; ++team)
                {
                    for (auto const& [dungeonId, entries] : RaidBrowserStore[team])
                    {
                        auto itr = entries.find(guid);
                        if (itr == entries.end())
                            continue;

                        dungeons.insert(dungeonId);
                        if (!hasComment)
                        {
                            comment = itr->second.comment;
                            hasComment = true;
                        }
                    }
                }

                return LfgUpdateData(LFG_UPDATETYPE_UPDATE_STATUS, state, std::move(dungeons), std::move(comment));
            }
            default:
                return LfgUpdateData(LFG_UPDATETYPE_UPDATE_STATUS, state, LfgDungeonSet());
        }
    }

    bool LFGMgr::IsSeasonActive(uint32 dungeonId)
    {
        switch (dungeonId)
        {
            case LFG_DUNGEON_HEADLESS_HORSEMAN:
                return IsHolidayActive(HOLIDAY_HALLOWS_END);
            case LFG_DUNGEON_FROST_LORD_AHUNE:
                return IsHolidayActive(HOLIDAY_FIRE_FESTIVAL);
            case LFG_DUNGEON_COREN_DIREBREW:
                return IsHolidayActive(HOLIDAY_BREWFEST);
            case LFG_DUNGEON_CROWN_CHEMICAL_CO:
                return IsHolidayActive(HOLIDAY_LOVE_IS_IN_THE_AIR);
        }
        return false;
    }

    void LFGMgr::SetupGroupMember(ObjectGuid guid, ObjectGuid gguid)
    {
        LfgDungeonSet dungeons;
        dungeons.insert(GetDungeon(gguid));
        SetSelectedDungeons(guid, dungeons);
        SetState(guid, GetState(gguid));
        SetGroup(guid, gguid);
        AddPlayerToGroup(gguid, guid);
    }

    bool LFGMgr::selectedRandomLfgDungeon(ObjectGuid guid)
    {
        if (GetState(guid) != LFG_STATE_NONE)
        {
            LfgDungeonSet const& dungeons = GetSelectedDungeons(guid);
            if (!dungeons.empty())
            {
                LFGDungeonData const* dungeon = GetLFGDungeon(*dungeons.begin());
                if (dungeon && (dungeon->type == LFG_TYPE_RANDOM || dungeon->seasonal))
                    return true;
            }
        }

        return false;
    }

    bool LFGMgr::inLfgDungeonMap(ObjectGuid guid, uint32 map, Difficulty difficulty)
    {
        if (!guid.IsGroup())
            guid = GetGroup(guid);

        if (uint32 dungeonId = GetDungeon(guid, true))
            if (LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId))
                if (uint32(dungeon->map) == map && dungeon->difficulty == difficulty)
                    return true;

        return false;
    }

    uint32 LFGMgr::GetLFGDungeonEntry(uint32 id)
    {
        if (id)
            if (LFGDungeonData const* dungeon = GetLFGDungeon(id))
                return dungeon->Entry();

        return 0;
    }

    LfgDungeonSet LFGMgr::GetRandomAndSeasonalDungeons(uint8 level, uint8 expansion)
    {
        LfgDungeonSet randomDungeons;
        for (lfg::LFGDungeonContainer::const_iterator itr = LfgDungeonStore.begin(); itr != LfgDungeonStore.end(); ++itr)
        {
            lfg::LFGDungeonData const& dungeon = itr->second;
            if ((dungeon.type == lfg::LFG_TYPE_RANDOM || (dungeon.seasonal && sLFGMgr->IsSeasonActive(dungeon.id))) &&
                dungeon.expansion <= expansion)
            {
                auto [minLevel, maxLevel] = GetDungeonLevelRange(dungeon, expansion);
                if (minLevel <= level && level <= maxLevel)
                    randomDungeons.insert(dungeon.Entry());
            }
        }
        return randomDungeons;
    }

    bool LFGMgr::IsDungeonDisabled(uint32 mapId, Difficulty difficulty) const
    {
        return sDisableMgr->IsDisabledFor(DISABLE_TYPE_MAP, mapId, nullptr, difficulty) ||
            sDisableMgr->IsDisabledFor(DISABLE_TYPE_LFG_MAP, mapId, nullptr);
    }

    bool LFGMgr::IsPlayerQueuedForRandomDungeon(ObjectGuid guid)
    {
        auto gguid = GetGroup(guid);
        if (!gguid)
            return false;

        return GroupsStore[gguid].IsRandomQueuedPlayer(guid);
    }
} // namespace lfg

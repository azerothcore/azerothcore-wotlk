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

#include "Group.h"
#include "AreaDefines.h"
#include "ArenaTeam.h"
#include "ArenaTeamMgr.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "ByteBuffer.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "GameTime.h"
#include "GroupMgr.h"
#include "InstanceSaveMgr.h"
#include "LFG.h"
#include "LFGMgr.h"
#include "Log.h"
#include "LootStore.h"
#include "Map.h"
#include "MapMgr.h"
#include "MiscPackets.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Optional.h"
#include "Player.h"
#include "PlayerDefines.h"
#include "PlayerMovementMgr.h"
#include "Position.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "TC9Sidecar.h"
#include "UpdateData.h"
#include "UpdateFieldFlags.h"
#include "Util.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <cstddef>
#include <shared_mutex>
#include <vector>

namespace
{
void SendGroupCancel(Player* player, std::string const& leaderName)
{
    WorldPacket data(SMSG_GROUP_CANCEL, leaderName.size() + 1);
    data << leaderName;
    player->SendDirectMessage(&data);
}

// Sends the packet to everybody in the roll, with the item slot at slotPos set to the one in the receiver's loot window
void SendToRollers(WorldPacket& data, std::size_t slotPos, Roll const& roll)
{
    for (auto const& [playerGuid, vote] : roll.playerVote)
    {
        if (vote == NOT_VALID)
            continue;

        Player* player = ObjectAccessor::FindConnectedPlayer(playerGuid);
        if (!player)
            continue;

        uint32 const slot = roll.GetSlotFor(playerGuid);
        if (slot >= MAX_NR_LOOT_ITEMS)
            continue;

        data.put<uint32>(slotPos, slot);
        player->SendDirectMessage(&data);
    }
}

void NotifyRolledItemRemoved(Roll const& roll, Loot& loot)
{
    if (roll.itemSlot >= loot.items.size())
        loot.NotifyQuestItemRemoved(roll.itemSlot - loot.items.size());
    else
        loot.NotifyItemRemoved(roll.itemSlot);
}

std::vector<Player*> CollectMasterLootCandidates(Group const* group, WorldObject const* lootedObject)
{
    std::vector<Player*> looters;
    for (GroupReference const* itr = group->GetFirstMember(); itr != nullptr; itr = itr->next())
    {
        Player* looter = itr->GetSource();
        if (group->IsMasterLootCandidate(looter, lootedObject))
            looters.push_back(looter);
    }

    return looters;
}

WorldPacket BuildMasterLootListPacket(std::vector<Player*> const& looters)
{
    WorldPacket data(SMSG_LOOT_MASTER_LIST, 1 + looters.size() * sizeof(ObjectGuid));
    data << uint8(looters.size());

    for (Player const* looter : looters)
        data << looter->GetGUID();

    return data;
}
}

Roll::Roll(ObjectGuid _guid, LootItem const& li, bool _lootedInRaid) : itemGUID(_guid), itemid(li.itemid),
    itemRandomPropId(li.randomPropertyId), itemRandomSuffix(li.randomSuffix), itemCount(li.count), lootedInRaid(_lootedInRaid),
    totalPlayersRolling(0), totalNeed(0), totalGreed(0), totalPass(0), itemSlot(0),
    rollVoteMask(ROLL_ALL_TYPE_NO_DISENCHANT), _timeoutTimer(LOOT_ROLL_TIMEOUT)
{
}

Roll::~Roll()
{
}

void Roll::setLoot(Loot* pLoot)
{
    lootedGUID = pLoot->sourceWorldObjectGUID;
    link(pLoot, this);
}

Loot* Roll::getLoot()
{
    return getTarget();
}

uint32 Roll::GetSlotFor(ObjectGuid playerGuid) const
{
    Loot const* loot = getTarget();
    return loot ? loot->GetSlotFor(itemSlot, playerGuid) : itemSlot;
}

bool Roll::IsVotePending(ObjectGuid playerGuid) const
{
    PlayerVote::const_iterator itr = playerVote.find(playerGuid);
    return itr != playerVote.end() && itr->second == NOT_EMITED_YET;
}

bool Roll::IsVoteAllowed(ObjectGuid playerGuid, uint8 choice) const
{
    if (choice >= MAX_ROLL_TYPE)
        return false;

    if (!(rollVoteMask & (1 << choice)))
        return false;

    if (choice == ROLL_NEED && !CanPlayerNeed(playerGuid))
        return false;

    return true;
}

static void SendRollWonItemViaMail(Player* player, LootItem const* lootItem, uint32 itemId)
{
    Item* mailItem = Item::CreateItem(itemId, lootItem->count, player, false, lootItem->randomPropertyId);
    if (!mailItem)
        return;

    AllowedLooterSet looters = lootItem->GetAllowedLooters();
    ItemTemplate const* proto = mailItem->GetTemplate();
    // Preserve the 2-hour group trade window the item would have had if stored directly.
    if (looters.size() > 1 && proto->GetMaxStackSize() == 1 &&
        (proto->Bonding == BIND_WHEN_PICKED_UP || proto->Bonding == BIND_QUEST_ITEM) &&
        sWorld->getBoolConfig(CONFIG_SET_BOP_ITEM_TRADEABLE))
    {
        mailItem->SetBinding(true);
        mailItem->SetSoulboundTradeable(looters);
        mailItem->SetUInt32Value(ITEM_FIELD_CREATE_PLAYED_TIME, player->GetTotalPlayedTime());

        std::string lootersStr;
        for (ObjectGuid const& guid : looters)
        {
            if (!lootersStr.empty())
                lootersStr += ' ';
            lootersStr += std::to_string(guid.GetCounter());
        }

        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_ITEM_BOP_TRADE);
        stmt->SetData(0, mailItem->GetGUID().GetCounter());
        stmt->SetData(1, lootersStr);
        CharacterDatabase.Execute(stmt);
    }

    player->SendItemRetrievalMail(mailItem);
}

static bool ShouldMailRollWonItem(Group const* group, Roll const* roll, InventoryResult msg)
{
    // Only mail when bags are genuinely full. Unique/max-count failures must
    // leave the item on the corpse so it can be re-rolled or freely looted.
    if (msg != EQUIP_ERR_INVENTORY_FULL)
        return false;

    uint32 mask = sWorld->getIntConfig(CONFIG_LFG_MAIL_ITEM_ON_FULL_INVENTORY);
    if (mask & MAIL_ITEM_ON_FULL_INVENTORY_FLAG_ALL_GROUPS)
        return true;

    if ((mask & MAIL_ITEM_ON_FULL_INVENTORY_FLAG_LFG) && group->isLFGGroup())
        return true;

    return (mask & MAIL_ITEM_ON_FULL_INVENTORY_FLAG_RAID) && roll->lootedInRaid;
}

// Ties for the highest roll are settled by a hidden roll: the nth tied player takes the lead with a 1 in n chance,
// which gives every tied player the same odds.
static bool TakesRollLead(uint8 rollNumber, uint8 highestRoll, uint32& tiedPlayers)
{
    if (rollNumber > highestRoll)
    {
        tiedPlayers = 1;
        return true;
    }

    return rollNumber == highestRoll && urand(1, ++tiedPlayers) == 1;
}

Group::Group() : m_leaderName(""), m_groupType(GROUPTYPE_NORMAL),
    m_dungeonDifficulty(DUNGEON_DIFFICULTY_NORMAL), m_raidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL),
    m_bfGroup(nullptr), m_bgGroup(nullptr), m_lootMethod(FREE_FOR_ALL), m_lootThreshold(ITEM_QUALITY_UNCOMMON),
    m_subGroupsCounts(nullptr), m_counter(0), LeaderOffline(false),
    _difficultyChangePreventionTime(0), _difficultyChangePreventionType(DIFFICULTY_PREVENTION_CHANGE_NONE)
{
    sScriptMgr->OnConstructGroup(this);
}

Group::~Group()
{
    sScriptMgr->OnDestructGroup(this);

    if (m_bgGroup)
    {
        LOG_DEBUG("bg.battleground", "Group::~Group: battleground group being deleted.");

        if (m_bgGroup->GetBgRaid(TEAM_ALLIANCE) == this)
        {
            m_bgGroup->SetBgRaid(TEAM_ALLIANCE, nullptr);
        }
        else if (m_bgGroup->GetBgRaid(TEAM_HORDE) == this)
        {
            m_bgGroup->SetBgRaid(TEAM_HORDE, nullptr);
        }
        else
            LOG_ERROR("bg.battleground", "Group::~Group: battleground group is not linked to the correct battleground.");
    }

    Rolls::iterator itr;
    while (!RollId.empty())
    {
        itr = RollId.begin();
        Roll* r = *itr;
        RollId.erase(itr);
        delete(r);
    }

    // Sub group counters clean up
    delete[] m_subGroupsCounts;
}

void Group::Update(uint32 diff)
{
    UpdateLootRolls(diff);

    if (!LeaderOffline || (m_groupType != GROUPTYPE_NORMAL && m_groupType != GROUPTYPE_RAID))
        return;

    LeaderOfflineTimer.Update(diff);
    if (LeaderOfflineTimer.Passed())
    {
        // ChangeLeader() stops the timer on success; with nobody online, keep the handover pending and retry
        if (!SelectNewPartyOrRaidLeader())
            LeaderOfflineTimer.Reset(10 * IN_MILLISECONDS);
    }
}

bool Group::SelectNewPartyOrRaidLeader()
{
    Player* newLeader = nullptr;

    // Attempt to give leadership to an assistant first
    if (m_groupType == GROUPTYPE_RAID)
    {
        for (MemberSlot const& memberSlot : m_memberSlots)
        {
            if (memberSlot.guid != m_leaderGuid && (memberSlot.flags & MEMBER_FLAG_ASSISTANT))
            {
                if (Player* player = ObjectAccessor::FindConnectedPlayer(memberSlot.guid))
                {
                    newLeader = player;
                    break;
                }
            }
        }
    }

    // If there aren't assistants in raid, or if the group is not a raid, pick the first available member
    if (!newLeader)
    {
        for (MemberSlot const& memberSlot : m_memberSlots)
        {
            if (memberSlot.guid == m_leaderGuid)
                continue;

            if (Player* player = ObjectAccessor::FindConnectedPlayer(memberSlot.guid))
            {
                newLeader = player;
                break;
            }
        }
    }

    if (!newLeader)
        return false;

    ChangeLeader(newLeader->GetGUID());
    SendUpdate();
    return m_leaderGuid == newLeader->GetGUID();
}

void Group::StartLeaderOfflineTimer()
{
    uint32 const seconds = sWorld->getIntConfig(isRaidGroup() ? CONFIG_GROUP_LEADER_OFFLINE_TIMER_RAID
        : CONFIG_GROUP_LEADER_OFFLINE_TIMER_PARTY);
    // 0 disables the handover: the leader keeps lead while offline
    if (!seconds)
        return;

    LeaderOffline = true;
    LeaderOfflineTimer.Reset(seconds * IN_MILLISECONDS);
}

void Group::StopLeaderOfflineTimer()
{
    LeaderOffline = false;
}

bool Group::Create(Player* leader)
{
    ObjectGuid leaderGuid = leader->GetGUID();
    ObjectGuid::LowType lowguid = sGroupMgr->GenerateGroupId();

    m_guid = ObjectGuid::Create<HighGuid::Group>(lowguid);
    m_leaderGuid = leaderGuid;
    m_leaderName = leader->GetName();

    if (isBGGroup() || isBFGroup())
        m_groupType = GROUPTYPE_BGRAID;

    if (m_groupType & GROUPTYPE_RAID)
        _initRaidSubGroupsCounter();

    if (!isLFGGroup())
        m_lootMethod = GROUP_LOOT;

    m_lootThreshold = ITEM_QUALITY_UNCOMMON;
    m_looterGuid = leaderGuid;
    m_masterLooterGuid.Clear();

    m_dungeonDifficulty = DUNGEON_DIFFICULTY_NORMAL;
    m_raidDifficulty = RAID_DIFFICULTY_10MAN_NORMAL;

    if (!isBGGroup() && !isBFGroup())
    {
        m_dungeonDifficulty = leader->GetDungeonDifficulty();
        m_raidDifficulty = leader->GetRaidDifficulty();

        // Store group in database
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_GROUP);

        uint8 index = 0;

        stmt->SetData(index++, lowguid);
        stmt->SetData(index++, m_leaderGuid.GetCounter());
        stmt->SetData(index++, uint8(m_lootMethod));
        stmt->SetData(index++, m_looterGuid.GetCounter());
        stmt->SetData(index++, uint8(m_lootThreshold));
        stmt->SetData(index++, m_targetIcons[0].GetRawValue());
        stmt->SetData(index++, m_targetIcons[1].GetRawValue());
        stmt->SetData(index++, m_targetIcons[2].GetRawValue());
        stmt->SetData(index++, m_targetIcons[3].GetRawValue());
        stmt->SetData(index++, m_targetIcons[4].GetRawValue());
        stmt->SetData(index++, m_targetIcons[5].GetRawValue());
        stmt->SetData(index++, m_targetIcons[6].GetRawValue());
        stmt->SetData(index++, m_targetIcons[7].GetRawValue());
        stmt->SetData(index++, uint8(m_groupType));
        stmt->SetData(index++, uint8(m_dungeonDifficulty));
        stmt->SetData(index++, uint8(m_raidDifficulty));
        stmt->SetData(index++, m_masterLooterGuid.GetCounter());

        CharacterDatabase.Execute(stmt);

        ASSERT(AddMember(leader)); // If the leader can't be added to a new group because it appears full, something is clearly wrong.

        sScriptMgr->OnCreate(this, leader);
    }
    else if (!AddMember(leader))
        return false;

    return true;
}

bool Group::LoadGroupFromDB(Field* fields)
{
    ObjectGuid::LowType groupLowGuid = fields[16].Get<uint32>();
    m_guid = ObjectGuid::Create<HighGuid::Group>(groupLowGuid);

    m_leaderGuid = ObjectGuid::Create<HighGuid::Player>(fields[0].Get<uint32>());

    // group leader not exist
    if (!sCharacterCache->GetCharacterNameByGuid(m_leaderGuid, m_leaderName))
    {
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_GROUP);
        stmt->SetData(0, groupLowGuid);
        trans->Append(stmt);
        stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_GROUP_MEMBER_ALL);
        stmt->SetData(0, groupLowGuid);
        trans->Append(stmt);
        CharacterDatabase.CommitTransaction(trans);
        stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_LFG_DATA);
        stmt->SetData(0, groupLowGuid);
        CharacterDatabase.Execute(stmt);
        return false;
    }

    m_lootMethod = LootMethod(fields[1].Get<uint8>());
    m_looterGuid = ObjectGuid::Create<HighGuid::Player>(fields[2].Get<uint32>());
    m_lootThreshold = ItemQualities(fields[3].Get<uint8>());

    for (uint8 i = 0; i < TARGETICONCOUNT; ++i)
        m_targetIcons[i].Set(fields[4 + i].Get<uint64>());

    m_groupType  = GroupType(fields[12].Get<uint8>());
    if (m_groupType & GROUPTYPE_RAID)
        _initRaidSubGroupsCounter();

    uint32 diff = fields[13].Get<uint8>();
    if (diff >= MAX_DUNGEON_DIFFICULTY)
        m_dungeonDifficulty = DUNGEON_DIFFICULTY_NORMAL;
    else
        m_dungeonDifficulty = Difficulty(diff);

    uint32 r_diff = fields[14].Get<uint8>();
    if (r_diff >= MAX_RAID_DIFFICULTY)
        m_raidDifficulty = RAID_DIFFICULTY_10MAN_NORMAL;
    else
        m_raidDifficulty = Difficulty(r_diff);

    m_masterLooterGuid = ObjectGuid::Create<HighGuid::Player>(fields[15].Get<uint32>());

    if (m_groupType & GROUPTYPE_LFG)
        sLFGMgr->_LoadFromDB(fields, GetGUID());

    return true;
}

void Group::LoadMemberFromDB(ObjectGuid::LowType guidLow, uint8 memberFlags, uint8 subgroup, uint8 roles)
{
    MemberSlot member;
    member.guid = ObjectGuid::Create<HighGuid::Player>(guidLow);

    // skip non-existed member
    if (!sCharacterCache->GetCharacterNameByGuid(member.guid, member.name))
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_GROUP_MEMBER);
        stmt->SetData(0, guidLow);
        stmt->SetData(1, GetGUID().GetCounter());
        CharacterDatabase.Execute(stmt);
        return;
    }

    member.group = subgroup;
    member.flags = memberFlags;
    member.roles = roles;

    m_memberSlots.push_back(member);

    if (!isBGGroup() && !isBFGroup())
    {
        sCharacterCache->UpdateCharacterGroup(ObjectGuid(HighGuid::Player, guidLow), GetGUID());
    }

    SubGroupCounterIncrease(subgroup);

    sLFGMgr->SetupGroupMember(member.guid, GetGUID());
}

void Group::ConvertToLFG(bool restricted /*= true*/)
{
    m_groupType = GroupType(m_groupType | GROUPTYPE_LFG);
    if (restricted)
    {
        m_groupType  = GroupType(m_groupType | GROUPTYPE_LFG_RESTRICTED);
        m_lootMethod = NEED_BEFORE_GREED;
    }

    if (!isBGGroup() && !isBFGroup())
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_GROUP_TYPE);

        stmt->SetData(0, uint8(m_groupType));
        stmt->SetData(1, GetGUID().GetCounter());

        CharacterDatabase.Execute(stmt);
    }

    SendUpdate();
}

bool Group::CheckLevelForRaid()
{
    for (member_citerator citr = m_memberSlots.begin(); citr != m_memberSlots.end(); ++citr)
        if (Player* player = ObjectAccessor::FindPlayer(citr->guid))
            if (player->GetLevel() < sConfigMgr->GetOption<int32>("Group.Raid.LevelRestriction", 10))
                return true;

    return false;
}

void Group::ConvertToRaid()
{
    m_groupType = GroupType(m_groupType | GROUPTYPE_RAID);

    _initRaidSubGroupsCounter();

    if (!sToCloud9Sidecar->ClusterModeEnabled() && !isBGGroup() && !isBFGroup())
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_GROUP_TYPE);

        stmt->SetData(0, uint8(m_groupType));
        stmt->SetData(1, GetGUID().GetCounter());

        CharacterDatabase.Execute(stmt);
    }

    SendUpdate();

    // update quest related GO states (quest activity dependent from raid membership)
    for (member_citerator citr = m_memberSlots.begin(); citr != m_memberSlots.end(); ++citr)
        if (Player* player = ObjectAccessor::FindPlayer(citr->guid))
            player->UpdateForQuestWorldObjects();

    // pussywizard: client automatically clears df "eye" near minimap, so remove from raid browser
    if (sLFGMgr->GetState(GetLeaderGUID()) == lfg::LFG_STATE_RAIDBROWSER)
        sLFGMgr->LeaveLfg(GetLeaderGUID());
}

bool Group::AddInvite(Player* player)
{
    if (!player || player->GetGroupInvite())
        return false;
    Group* group = player->GetGroup();
    if (group && (group->isBGGroup() || group->isBFGroup()))
        group = player->GetOriginalGroup();
    if (group)
        return false;

    RemoveInvite(player);

    m_invitees.insert(player);

    player->SetGroupInvite(this);

    sScriptMgr->OnGroupInviteMember(this, player->GetGUID());

    return true;
}

bool Group::AddLeaderInvite(Player* player)
{
    if (!AddInvite(player))
        return false;

    m_leaderGuid = player->GetGUID();
    m_leaderName = player->GetName();
    return true;
}

void Group::RemoveInvite(Player* player, bool sendCancel /* = false */)
{
    if (!player)
        return;

    m_invitees.erase(player);

    // Clear pending invite from current group, keep an invite from another group.
    if (player->GetGroupInvite() == this)
    {
        player->SetGroupInvite(nullptr);

        if (sendCancel && player->GetGUID() != m_leaderGuid)
            SendGroupCancel(player, m_leaderName);
    }
}

void Group::RemoveAllInvites(bool sendCancel /* = false */)
{
    for (Player* invitee : m_invitees)
    {
        if (invitee && invitee->GetGroupInvite() == this)
        {
            invitee->SetGroupInvite(nullptr);

            if (sendCancel && invitee->GetGUID() != m_leaderGuid)
                SendGroupCancel(invitee, m_leaderName);
        }
    }

    m_invitees.clear();
}

Player* Group::GetInvited(ObjectGuid guid) const
{
    for (InvitesList::const_iterator itr = m_invitees.begin(); itr != m_invitees.end(); ++itr)
    {
        if ((*itr) && (*itr)->GetGUID() == guid)
            return (*itr);
    }
    return nullptr;
}

Player* Group::GetInvited(std::string const& name) const
{
    for (InvitesList::const_iterator itr = m_invitees.begin(); itr != m_invitees.end(); ++itr)
    {
        if ((*itr) && (*itr)->GetName() == name)
            return (*itr);
    }
    return nullptr;
}

bool Group::AddMember(Player* player, uint8 roles /* = 0 */)
{
    if (!player)
        return false;

    // Get first not-full group
    uint8 subGroup = 0;
    if (m_subGroupsCounts)
    {
        bool groupFound = false;
        for (; subGroup < MAX_RAID_SUBGROUPS; ++subGroup)
        {
            if (m_subGroupsCounts[subGroup] < MAXGROUPSIZE)
            {
                groupFound = true;
                break;
            }
        }
        // We are raid group and no one slot is free
        if (!groupFound)
            return false;
    }

    MemberSlot member;
    member.guid      = player->GetGUID();
    member.name      = player->GetName();
    member.group     = subGroup;
    member.flags     = 0;
    member.roles     = roles;
    m_memberSlots.push_back(member);

    if (!isBGGroup() && !isBFGroup())
    {
        sCharacterCache->UpdateCharacterGroup(player->GetGUID(), GetGUID());
    }

    SubGroupCounterIncrease(subGroup);

    // The inviting group keeps a raw Player* that would dangle once the player logs out
    if (Group* invitingGroup = player->GetGroupInvite())
    {
        if (invitingGroup != this && !invitingGroup->IsCreated())
            player->UninviteFromGroup(true);
        else
            invitingGroup->RemoveInvite(player, true);
    }

    if (player->GetGroup())
    {
        if (isBGGroup() || isBFGroup()) // if player is in group and he is being added to BG raid group, then call SetBattlegroundRaid()
            player->SetBattlegroundOrBattlefieldRaid(this, subGroup);
        else //if player is in bg raid and we are adding him to normal group, then call SetOriginalGroup()
            player->SetOriginalGroup(this, subGroup);
    }
    else //if player is not in group, then call set group
        player->SetGroup(this, subGroup);

    // if the same group invites the player back, cancel the homebind timer
    _cancelHomebindIfInstance(player);

    if (!isBGGroup() && !isBFGroup())
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_GROUP_MEMBER);
        stmt->SetData(0, GetGUID().GetCounter());
        stmt->SetData(1, member.guid.GetCounter());
        stmt->SetData(2, member.flags);
        stmt->SetData(3, member.group);
        stmt->SetData(4, member.roles);
        CharacterDatabase.Execute(stmt);
    }

    SendUpdate();

    if (player)
    {
        sScriptMgr->OnGroupAddMember(this, player->GetGUID());

        if (!IsLeader(player->GetGUID()) && !isBGGroup() && !isBFGroup())
        {
            Player::ResetInstances(player->GetGUID(), INSTANCE_RESET_GROUP_JOIN, false);

            if (player->GetDungeonDifficulty() != GetDungeonDifficulty())
            {
                player->SetDungeonDifficulty(GetDungeonDifficulty());
                player->SendDungeonDifficulty(true);
            }
            if (player->GetRaidDifficulty() != GetRaidDifficulty())
            {
                player->SetRaidDifficulty(GetRaidDifficulty());
                player->SendRaidDifficulty(true);
            }
        }
        else if (IsLeader(player->GetGUID()) && isLFGGroup()) // pussywizard
        {
            Player::ResetInstances(player->GetGUID(), INSTANCE_RESET_GROUP_JOIN, false);
        }

        // the other members may still hold this player's auras from an earlier group
        player->ResendPartyAuras();
        player->SetGroupUpdateFlag(GROUP_UPDATE_FULL);
        UpdatePlayerOutOfRange(player);

        // quest related GO state dependent from raid membership
        if (isRaidGroup())
            player->UpdateForQuestWorldObjects();

        {
            // Broadcast new player group member fields to rest of the group
            player->SetFieldNotifyFlag(UF_FLAG_PARTY_MEMBER);

            UpdateData groupData;
            WorldPacket groupDataPacket;

            // Broadcast group members' fields to player
            for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
            {
                if (itr->GetSource() == player) // pussywizard: no check same map, adding members is single threaded
                {
                    continue;
                }

                if (Player* itrMember = itr->GetSource())
                {
                    if (player->HaveAtClient(itrMember))
                    {
                        itrMember->SetFieldNotifyFlag(UF_FLAG_PARTY_MEMBER);
                        itrMember->BuildValuesUpdateBlockForPlayer(&groupData, player);
                        itrMember->RemoveFieldNotifyFlag(UF_FLAG_PARTY_MEMBER);
                    }

                    if (itrMember->HaveAtClient(player))
                    {
                        UpdateData newData;
                        WorldPacket newDataPacket;
                        player->BuildValuesUpdateBlockForPlayer(&newData, itrMember);
                        if (newData.HasData())
                        {
                            newData.BuildPacket(newDataPacket);
                            itrMember->SendDirectMessage(&newDataPacket);
                        }
                    }
                }
            }

            if (groupData.HasData())
            {
                groupData.BuildPacket(groupDataPacket);
                player->SendDirectMessage(&groupDataPacket);
            }

            player->RemoveFieldNotifyFlag(UF_FLAG_PARTY_MEMBER);
        }
    }

    return true;
}

void Group::AddMemberWithGuid(ObjectGuid guid)
{
    // Idempotent under sidecar event redelivery: never duplicate a MemberSlot.
    if (IsMember(guid))
        return;

    if (Player* player = ObjectAccessor::FindPlayer(guid))
    {
        AddMember(player);
        return;
    }

    // Get first not-full group
    uint8 subGroup = 0;
    if (m_subGroupsCounts)
    {
        bool groupFound = false;
        for (; subGroup < MAX_RAID_SUBGROUPS; ++subGroup)
        {
            if (m_subGroupsCounts[subGroup] < MAXGROUPSIZE)
            {
                groupFound = true;
                break;
            }
        }
        // We are raid group and no one slot is free
        if (!groupFound)
            return;
    }

    MemberSlot member;
    member.guid      = guid;
    sCharacterCache->GetCharacterNameByGuid(guid, member.name);
    member.group     = subGroup;
    member.flags     = 0;
    member.roles     = 0;
    m_memberSlots.push_back(member);

    if (!isBGGroup() && !isBFGroup())
    {
        sCharacterCache->UpdateCharacterGroup(guid, GetGUID());
    }

    SubGroupCounterIncrease(subGroup);
}

bool Group::RemoveMember(ObjectGuid guid, RemoveMethod const& method /*= GROUP_REMOVEMETHOD_DEFAULT*/, ObjectGuid kicker /*= ObjectGuid::Empty*/, char const* reason /*= nullptr*/)
{
    BroadcastGroupUpdate();

    // LFG group vote kick handled in scripts
    if (isLFGGroup(true) && method == GROUP_REMOVEMETHOD_KICK)
    {
        sLFGMgr->InitBoot(GetGUID(), kicker, guid, std::string(reason ? reason : ""));
        return m_memberSlots.size() > 0;
    }

    // remove member and change leader (if need) only if strong more 2 members _before_ member remove (BG/BF allow 1 member group),
    // except in cluster mode, where this branch is taken for any size: the group
    // service owns the group lifecycle and local Disband() is a no-op, so always
    // unlink the removed member here; waiting for the disband event leaves the
    // last two members with a dangling group pointer whenever that event is lost
    // (group service restart).
    if (GetMembersCount() > ((isBGGroup() || isLFGGroup() || isBFGroup()) ? 1u : 2u)
        || (sToCloud9Sidecar->ClusterModeEnabled() && !isBGGroup() && !isBFGroup()))
    {
        Player* player = ObjectAccessor::FindConnectedPlayer(guid);
        if (player)
        {
            // Battleground group handling
            if (isBGGroup() || isBFGroup())
                player->RemoveFromBattlegroundOrBattlefieldRaid();
            else
                // Regular group
            {
                if (player->GetOriginalGroup() == this)
                    player->SetOriginalGroup(nullptr);
                else
                    player->SetGroup(nullptr);

                // quest related GO state dependent from raid membership
                player->UpdateForQuestWorldObjects();
            }

            // BG/BF groups stay locally owned in cluster mode (see the gates above),
            // so their removal packets must not be delegated to the group service.
            if (!sToCloud9Sidecar->ClusterModeEnabled() || isBGGroup() || isBFGroup())
            {
                // The player may still be in a group: the battleground or battlefield raid when removed from the
                // original group, or the original group when removed from the raid. Send it instead of an uninvite
                // or empty list, which would clear that group on the client
                if (Group* group = player->GetGroup())
                    group->SendUpdateToPlayer(player->GetGUID());
                else
                {
                    WorldPacket data;
                    if (method == GROUP_REMOVEMETHOD_KICK || method == GROUP_REMOVEMETHOD_KICK_LFG)
                    {
                        data.Initialize(SMSG_GROUP_UNINVITE, 0);
                        player->GetSession()->SendPacket(&data);
                    }

                    // Do we really need to send this opcode?
                    data.Initialize(SMSG_GROUP_LIST, 1 + 1 + 1 + 1 + 8 + 4 + 4 + 8);
                    data << uint8(0x10) << uint8(0) << uint8(0) << uint8(0);
                    data << m_guid << uint32(m_counter) << uint32(0) << uint64(0);
                    player->GetSession()->SendPacket(&data);
                }
            }
        }

        // Remove player from group in DB
        if (!isBGGroup() && !isBFGroup())
        {
            CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_GROUP_MEMBER);
            stmt->SetData(0, guid.GetCounter());
            stmt->SetData(1, GetGUID().GetCounter());
            CharacterDatabase.Execute(stmt);
        }

        // Remove player from loot rolls
        RemovePlayerFromRolls(guid);

        // Update subgroups
        member_witerator slot = _getMemberWSlot(guid);
        if (slot != m_memberSlots.end())
        {
            SubGroupCounterDecrease(slot->group);
            m_memberSlots.erase(slot);

            if (!isBGGroup() && !isBFGroup())
            {
                sCharacterCache->ClearCharacterGroup(guid);
            }
        }

        // Pick new leader if necessary
        if (m_leaderGuid == guid)
        {
            bool leaderChanged = false;
            for (member_witerator itr = m_memberSlots.begin(); itr != m_memberSlots.end(); ++itr)
            {
                if (ObjectAccessor::FindConnectedPlayer(itr->guid))
                {
                    ChangeLeader(itr->guid);
                    leaderChanged = true;
                    break;
                }
            }

            // When nobody is online, keep leadership on a remaining member so the saved group stays valid
            if (!leaderChanged && !isLFGGroup() && !isBGGroup() && !isBFGroup() &&
                !sToCloud9Sidecar->ClusterModeEnabled() && m_memberSlots.size() >= 2u)
            {
                member_witerator newLeaderSlot = m_memberSlots.begin();
                ObjectGuid const oldLeaderGuid = m_leaderGuid;

                CharacterDatabasePreparedStatement* stmt =
                    CharacterDatabase.GetPreparedStatement(CHAR_UPD_GROUP_LEADER);
                stmt->SetData(0, newLeaderSlot->guid.GetCounter());
                stmt->SetData(1, GetGUID().GetCounter());

                if (newLeaderSlot->flags & MEMBER_FLAG_ASSISTANT)
                {
                    ToggleGroupMemberFlag(newLeaderSlot, MEMBER_FLAG_ASSISTANT, false);

                    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
                    trans->Append(stmt);

                    CharacterDatabasePreparedStatement* flagStmt =
                        CharacterDatabase.GetPreparedStatement(CHAR_UPD_GROUP_MEMBER_FLAG);
                    flagStmt->SetData(0, newLeaderSlot->flags);
                    flagStmt->SetData(1, newLeaderSlot->guid.GetCounter());
                    trans->Append(flagStmt);

                    CharacterDatabase.CommitTransaction(trans);
                }
                else
                    CharacterDatabase.Execute(stmt);

                sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(newLeaderSlot->guid);
                sInstanceSaveMgr->CopyBinds(oldLeaderGuid, newLeaderSlot->guid);

                if (player)
                    player->RemovePlayerFlag(PLAYER_FLAGS_GROUP_LEADER);

                m_leaderGuid = newLeaderSlot->guid;
                m_leaderName = newLeaderSlot->name;

                StartLeaderOfflineTimer();

                sScriptMgr->OnGroupChangeLeader(this, m_leaderGuid, oldLeaderGuid);
            }
        }

        _homebindIfInstance(player);
        if (!isBGGroup() && !isBFGroup())
            Player::ResetInstances(guid, INSTANCE_RESET_GROUP_LEAVE, false);

        sScriptMgr->OnGroupRemoveMember(this, guid, method, kicker, reason);

        SendUpdate();

        if (isLFGGroup() && GetMembersCount() == 1)
        {
            Player* leader = ObjectAccessor::FindConnectedPlayer(GetLeaderGUID());
            uint32 mapId = sLFGMgr->GetDungeonMapId(GetGUID());
            lfg::LfgState state = sLFGMgr->GetState(GetGUID());
            if (!mapId || !leader || (leader->IsAlive() && leader->GetMapId() != mapId) || state == lfg::LFG_STATE_NONE)
            {
                Disband();
                return false;
            }
        }

        // Count offline members too for normal parties and raids; keep online-only check for LFG, BG and BF groups
        if ((isLFGGroup() || isBGGroup() || isBFGroup()) ? (m_memberMgr.getSize() < 1u) : (GetMembersCount() < 2u))
        {
            Disband();
            return false;
        }

        return true;
    }
    // If group size before player removal <= 2 then disband it
    else
    {
        // As in the branch above: a player who leaves or is kicked can't win a roll the disband settles
        RemovePlayerFromRolls(guid);

        sScriptMgr->OnGroupRemoveMember(this, guid, method, kicker, reason);
        Disband();
        return false;
    }
}

void Group::ChangeLeader(ObjectGuid newLeaderGuid)
{
    member_witerator slot = _getMemberWSlot(newLeaderGuid);

    if (slot == m_memberSlots.end())
        return;

    Player* newLeader = ObjectAccessor::FindConnectedPlayer(slot->guid);

    // Don't allow switching leader to offline players
    if (!newLeader)
        return;

    if (!isBGGroup() && !isBFGroup())
    {
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        // Update the group leader
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_GROUP_LEADER);
        stmt->SetData(0, newLeader->GetGUID().GetCounter());
        stmt->SetData(1, GetGUID().GetCounter());
        trans->Append(stmt);
        CharacterDatabase.CommitTransaction(trans);

        sInstanceSaveMgr->CopyBinds(m_leaderGuid, newLeaderGuid, newLeader);
    }

    StopLeaderOfflineTimer();
    ObjectGuid const oldLeaderGuid = m_leaderGuid;
    m_leaderGuid = newLeader->GetGUID();
    m_leaderName = newLeader->GetName();

    if (Player* oldLeader = ObjectAccessor::FindConnectedPlayer(oldLeaderGuid))
        oldLeader->UpdateGroupLeaderFlag();

    newLeader->UpdateGroupLeaderFlag();
    ToggleGroupMemberFlag(slot, MEMBER_FLAG_ASSISTANT, false);

    WorldPacket data(SMSG_GROUP_SET_LEADER, m_leaderName.size() + 1);
    data << slot->name;
    BroadcastPacket(&data, true);

    sScriptMgr->OnGroupChangeLeader(this, newLeaderGuid, oldLeaderGuid); // This hook should be executed at the end
}

void Group::ForcedDisband(bool hideDestroy /* = false */)
{
    sScriptMgr->OnGroupDisband(this);

    // Settle open rolls: only CountTheRoll unblocks a rolled item, and the looted object's roll timer
    // can't once the group is gone, so the item would stay locked
    while (!RollId.empty())
        CountTheRoll(RollId.begin());

    Player* player;

    for (member_citerator citr = m_memberSlots.begin(); citr != m_memberSlots.end(); ++citr)
    {
        if (!isBGGroup() && !isBFGroup())
        {
            sCharacterCache->ClearCharacterGroup(citr->guid);
        }

        player = ObjectAccessor::FindConnectedPlayer(citr->guid);

        _homebindIfInstance(player);
        if (!isBGGroup() && !isBFGroup())
            Player::ResetInstances(citr->guid, INSTANCE_RESET_GROUP_LEAVE, false);

        if (!player)
            continue;

        //we cannot call _removeMember because it would invalidate member iterator
        //if we are removing player from battleground raid
        if (isBGGroup() || isBFGroup())
            player->RemoveFromBattlegroundOrBattlefieldRaid();
        else
        {
            //we can remove player who is in battleground from his original group
            if (player->GetOriginalGroup() == this)
                player->SetOriginalGroup(nullptr);
            else
                player->SetGroup(nullptr);
        }

        // quest related GO state dependent from raid membership
        if (isRaidGroup())
            player->UpdateForQuestWorldObjects();

        // The player may still belong to another group (original group after a BG/BF raid ends, or BG/BF raid after
        // the original group ends). Refresh only this player and skip SMSG_GROUP_DESTROYED so the client keeps it.
        if (Group* group = player->GetGroup())
            group->SendUpdateToPlayer(player->GetGUID());
        else
        {
            WorldPacket data;
            if (!hideDestroy)
            {
                data.Initialize(SMSG_GROUP_DESTROYED, 0);
                player->SendDirectMessage(&data);
            }

            data.Initialize(SMSG_GROUP_LIST, 1 + 1 + 1 + 1 + 8 + 4 + 4 + 8);
            data << uint8(0x10) << uint8(0) << uint8(0) << uint8(0);
            data << m_guid << uint32(m_counter) << uint32(0) << uint64(0);
            player->SendDirectMessage(&data);
        }
    }
    RollId.clear();
    m_memberSlots.clear();

    RemoveAllInvites(true);

    if (!isBGGroup() && !isBFGroup())
    {
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_GROUP);
        stmt->SetData(0, GetGUID().GetCounter());
        trans->Append(stmt);

        stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_GROUP_MEMBER_ALL);
        stmt->SetData(0, GetGUID().GetCounter());
        trans->Append(stmt);

        CharacterDatabase.CommitTransaction(trans);

        stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_LFG_DATA);
        stmt->SetData(0, GetGUID().GetCounter());
        CharacterDatabase.Execute(stmt);
    }

    sGroupMgr->RemoveGroup(this);
    delete this;
}

void Group::Disband(bool hideDestroy /* = false */)
{
    if (sToCloud9Sidecar->ClusterModeEnabled() && !this->isBFGroup() && !this->isBGGroup())
        return;

    ForcedDisband(hideDestroy);
}

/*********************************************************/
/***                   LOOT SYSTEM                     ***/
/*********************************************************/

void Group::SendLootStartRoll(uint32 CountDown, uint32 mapid, Roll const& r)
{
    for (auto const& [playerGuid, vote] : r.playerVote)
        if (vote == NOT_EMITED_YET)
            SendLootStartRollToPlayer(CountDown, mapid, ObjectAccessor::FindConnectedPlayer(playerGuid),
                                      r.CanPlayerNeed(playerGuid), r);
}

void Group::SendPendingRollsToPlayer(Player* player, Map* map)
{
    for (Roll* roll : RollId)
    {
        auto itr = roll->playerVote.find(player->GetGUID());
        if (itr == roll->playerVote.end())
            continue;

        if (itr->second != NOT_EMITED_YET)
            continue;

        if (!roll->isValid())
            continue;

        SendLootStartRollToPlayer(roll->GetTimeLeft(), map->GetId(), player,
                                  roll->CanPlayerNeed(player->GetGUID()), *roll);
    }
}

void Group::SendLootStartRollToPlayer(uint32 countDown, uint32 mapId, Player* p, bool canNeed, Roll const& r)
{
    if (!p)
        return;

    WorldPacket data(SMSG_LOOT_START_ROLL, (8 + 4 + 4 + 4 + 4 + 4 + 4 + 1));
    data << r.lootedGUID;                                   // guid of the looted object
    data << uint32(mapId);                                  // 3.3.3 mapid
    data << uint32(r.GetSlotFor(p->GetGUID()));             // itemslot
    data << uint32(r.itemid);                               // the itemEntryId for the item that shall be rolled for
    data << uint32(r.itemRandomSuffix);                     // randomSuffix
    data << uint32(r.itemRandomPropId);                     // item random property ID
    data << uint32(r.itemCount);                            // items in stack
    data << uint32(countDown);                              // the countdown time to choose "need" or "greed"
    uint8 voteMask = r.rollVoteMask;
    if (!canNeed)
        voteMask &= ~ROLL_FLAG_TYPE_NEED;
    data << uint8(voteMask);                                // roll type mask

    p->SendDirectMessage(&data);
}

void Group::SendLootRoll(ObjectGuid sourceGuid, ObjectGuid targetGuid, uint8 rollNumber, uint8 rollType, Roll const& roll, bool autoPass)
{
    WorldPacket data(SMSG_LOOT_ROLL, (8 + 4 + 8 + 4 + 4 + 4 + 1 + 1 + 1));
    data << sourceGuid;                                     // guid of the looted object
    std::size_t const slotPos = data.wpos();
    data << uint32(0);                                      // slot, set for each receiver
    data << targetGuid;
    data << uint32(roll.itemid);                            // the itemEntryId for the item that shall be rolled for
    data << uint32(roll.itemRandomSuffix);                  // randomSuffix
    data << uint32(roll.itemRandomPropId);                  // Item random property ID
    data << uint8(rollNumber);                              // 0: "Need for: [item name]" > 127: "you passed on: [item name]"      Roll number
    data << uint8(rollType);                                // 0: "Need for: [item name]" 0: "You have selected need for [item name] 1: need roll 2: greed roll
    data << uint8(autoPass);                                // 1: "You automatically passed on: %s because you cannot loot that item."

    SendToRollers(data, slotPos, roll);
}

void Group::SendLootRollWon(ObjectGuid sourceGuid, ObjectGuid targetGuid, uint8 rollNumber, uint8 rollType, Roll const& roll)
{
    WorldPacket data(SMSG_LOOT_ROLL_WON, (8 + 4 + 4 + 4 + 4 + 8 + 1 + 1));
    data << sourceGuid;                                     // guid of the looted object
    std::size_t const slotPos = data.wpos();
    data << uint32(0);                                      // slot, set for each receiver
    data << uint32(roll.itemid);                            // the itemEntryId for the item that shall be rolled for
    data << uint32(roll.itemRandomSuffix);                  // randomSuffix
    data << uint32(roll.itemRandomPropId);                  // Item random property
    data << targetGuid;                                     // guid of the player who won.
    data << uint8(rollNumber);                              // rollnumber realted to SMSG_LOOT_ROLL
    data << uint8(rollType);                                // rollType related to SMSG_LOOT_ROLL

    SendToRollers(data, slotPos, roll);
}

void Group::SendLootAllPassed(Roll const& roll)
{
    WorldPacket data(SMSG_LOOT_ALL_PASSED, (8 + 4 + 4 + 4 + 4));
    data << roll.lootedGUID;                                   // Guid of the looted object
    std::size_t const slotPos = data.wpos();
    data << uint32(0);                                         // Item loot slot, set for each receiver
    data << uint32(roll.itemid);                               // The itemEntryId for the item that shall be rolled for
    data << uint32(roll.itemRandomPropId);                     // Item random property ID
    data << uint32(roll.itemRandomSuffix);                     // Item random suffix ID

    SendToRollers(data, slotPos, roll);
}

// notify group members which player is the allowed looter for the given creature
void Group::SendLooter(Creature* creature, Player* groupLooter)
{
    ASSERT(creature);

    WorldPacket data(SMSG_LOOT_LIST, (8 + 8));
    data << creature->GetGUID();

    if (GetLootMethod() == MASTER_LOOT && creature->loot.hasOverThresholdItem())
        data << GetMasterLooterGuid().WriteAsPacked();
    else
        data << uint8(0);

    if (groupLooter)
        data << groupLooter->GetPackGUID();
    else
        data << uint8(0);

    BroadcastPacket(&data, false);
}

bool CanRollOnItem(LootItem const& item, Player const* player, Loot* loot, uint32 itemSlot)
{
    // The client has no loot window slot for it
    if (loot->GetSlotFor(itemSlot, player->GetGUID()) >= MAX_NR_LOOT_ITEMS)
        return false;

    // Players can't roll on unique items if they already reached the maximum quantity of that item
    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(item.itemid);
    if (!proto)
        return false;

    uint32 itemCount = player->GetItemCount(item.itemid, true);
    if ((proto->MaxCount > 0 && static_cast<int32>(itemCount) >= proto->MaxCount))
        return false;

    if (!item.AllowedForPlayer(player, loot->sourceWorldObjectGUID))
        return false;

    return true;
}

void Group::StartLootRoll(Roll* roll, LootItem& item, WorldObject* lootedObject)
{
    for (auto const& [playerGuid, vote] : roll->playerVote)
    {
        if (vote != PASS)
            continue;

        // Not an automatic pass for a player who can loot the item, but has "Pass on Loot" enabled
        if (Player* player = ObjectAccessor::FindPlayer(playerGuid))
            SendLootRoll(roll->lootedGUID, playerGuid, 128, ROLL_PASS, *roll,
                         !CanRollOnItem(item, player, roll->getLoot(), roll->itemSlot));
    }

    if (roll->totalPass == roll->totalPlayersRolling)
    {
        // Nobody rolls, so everyone allowed to loot the item can take it now, a player who comes back later included
        SendLootAllPassed(*roll);
        delete roll;
        return;
    }

    item.is_blocked = true;
    SendLootStartRoll(LOOT_ROLL_TIMEOUT, lootedObject->GetMapId(), *roll);
    RollId.push_back(roll);

    if (Creature* creature = lootedObject->ToCreature())
    {
        creature->m_groupLootTimer = LOOT_ROLL_TIMEOUT;
        creature->lootingGroupLowGUID = GetGUID().GetCounter();
    }
    else if (GameObject* go = lootedObject->ToGameObject())
    {
        go->m_groupLootTimer = LOOT_ROLL_TIMEOUT;
        go->lootingGroupLowGUID = GetGUID().GetCounter();
    }
}

void Group::GroupLoot(Loot* loot, WorldObject* pLootedObject)
{
    std::vector<LootItem>::iterator i;
    ItemTemplate const* item;
    uint8 itemSlot = 0;

    for (i = loot->items.begin(); i != loot->items.end(); ++i, ++itemSlot)
    {
        if (i->freeforall || i->is_looted)
            continue;

        item = sObjectMgr->GetItemTemplate(i->itemid);
        if (!item)
        {
            continue;
        }

        // roll for over-threshold item if it's one-player loot
        if (item->Quality >= uint32(m_lootThreshold))
        {
            ObjectGuid newitemGUID = ObjectGuid::Create<HighGuid::Item>(sObjectMgr->GetGenerator<HighGuid::Item>().Generate());
            Roll* r = new Roll(newitemGUID, *i, pLootedObject->GetMap()->IsRaid());

            //a vector is filled with only near party members
            for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
            {
                Player* member = itr->GetSource();
                if (!member || !member->GetSession())
                    continue;

                bool canLoot = member->IsAtLootRewardDistance(pLootedObject);
                if (!canLoot && !pLootedObject->GetAllowedLooters().empty())
                    canLoot = pLootedObject->HasAllowedLooter(member->GetGUID());

                if (canLoot)
                {
                    r->totalPlayersRolling++;

                    RollVote vote = NOT_EMITED_YET;
                    if (member->GetPassOnGroupLoot() || !CanRollOnItem(*i, member, loot, itemSlot))
                    {
                        vote = PASS;
                        ++r->totalPass;
                    }
                    else if (!sScriptMgr->OnPlayerCanRollNeed(member, item, *i, pLootedObject))
                        r->DisallowNeed(member->GetGUID());

                    r->playerVote[member->GetGUID()] = vote;
                }
            }

            if (r->totalPlayersRolling > 0)
            {
                r->setLoot(loot);
                r->itemSlot = itemSlot;
                if (CanDisenchant(item))
                    r->rollVoteMask |= ROLL_FLAG_TYPE_DISENCHANT;

                StartLootRoll(r, *i, pLootedObject);
            }
            else
                delete r;
        }
        else
            i->is_underthreshold = true;
    }

    for (i = loot->quest_items.begin(); i != loot->quest_items.end(); ++i, ++itemSlot)
    {
        if (!i->follow_loot_rules || i->is_looted)
            continue;

        item = sObjectMgr->GetItemTemplate(i->itemid);
        if (!item)
        {
            continue;
        }

        ObjectGuid newitemGUID = ObjectGuid::Create<HighGuid::Item>(sObjectMgr->GetGenerator<HighGuid::Item>().Generate());
        Roll* r = new Roll(newitemGUID, *i, pLootedObject->GetMap()->IsRaid());

        //a vector is filled with only near party members
        for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
        {
            Player* member = itr->GetSource();
            if (!member || !member->GetSession())
                continue;

            bool canLoot = member->IsAtLootRewardDistance(pLootedObject);
            if (!canLoot && !pLootedObject->GetAllowedLooters().empty())
                canLoot = pLootedObject->HasAllowedLooter(member->GetGUID());

            if (canLoot)
            {
                r->totalPlayersRolling++;

                RollVote vote = NOT_EMITED_YET;
                if (member->GetPassOnGroupLoot() || !CanRollOnItem(*i, member, loot, itemSlot))
                {
                    vote = PASS;
                    ++r->totalPass;
                }
                r->playerVote[member->GetGUID()] = vote;
            }
        }

        if (r->totalPlayersRolling > 0)
        {
            r->setLoot(loot);
            r->itemSlot = itemSlot;

            StartLootRoll(r, *i, pLootedObject);
        }
        else
            delete r;
    }
}

void Group::NeedBeforeGreed(Loot* loot, WorldObject* lootedObject)
{
    ItemTemplate const* item;
    uint8 itemSlot = 0;
    for (std::vector<LootItem>::iterator i = loot->items.begin(); i != loot->items.end(); ++i, ++itemSlot)
    {
        if (i->freeforall || i->is_looted)
            continue;

        item = sObjectMgr->GetItemTemplate(i->itemid);

        //roll for over-threshold item if it's one-player loot
        if (item->Quality >= uint32(m_lootThreshold))
        {
            ObjectGuid newitemGUID = ObjectGuid::Create<HighGuid::Item>(sObjectMgr->GetGenerator<HighGuid::Item>().Generate());
            Roll* r = new Roll(newitemGUID, *i, lootedObject->GetMap()->IsRaid());

            for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
            {
                Player* playerToRoll = itr->GetSource();
                if (!playerToRoll || !playerToRoll->GetSession())
                    continue;

                bool canLoot = playerToRoll->IsAtLootRewardDistance(lootedObject);
                if (!canLoot && !lootedObject->GetAllowedLooters().empty())
                    canLoot = lootedObject->HasAllowedLooter(playerToRoll->GetGUID());

                if (canLoot)
                {
                    r->totalPlayersRolling++;

                    RollVote vote = NOT_EMITED_YET;
                    if (playerToRoll->GetPassOnGroupLoot() || !CanRollOnItem(*i, playerToRoll, loot, itemSlot))
                    {
                        vote = PASS;
                        ++r->totalPass;
                    }
                    else if (playerToRoll->CanRollNeedForItem(item) != EQUIP_ERR_OK ||
                             !sScriptMgr->OnPlayerCanRollNeed(playerToRoll, item, *i, lootedObject))
                        r->DisallowNeed(playerToRoll->GetGUID());

                    r->playerVote[playerToRoll->GetGUID()] = vote;
                }
            }

            if (r->totalPlayersRolling > 0)
            {
                r->setLoot(loot);
                r->itemSlot = itemSlot;
                if (CanDisenchant(item))
                    r->rollVoteMask |= ROLL_FLAG_TYPE_DISENCHANT;

                if (item->HasFlag2(ITEM_FLAG2_CAN_ONLY_ROLL_GREED))
                    r->rollVoteMask &= ~ROLL_FLAG_TYPE_NEED;

                StartLootRoll(r, *i, lootedObject);
            }
            else
                delete r;
        }
        else
            i->is_underthreshold = true;
    }

    for (std::vector<LootItem>::iterator i = loot->quest_items.begin(); i != loot->quest_items.end(); ++i, ++itemSlot)
    {
        if (!i->follow_loot_rules || i->is_looted)
            continue;

        item = sObjectMgr->GetItemTemplate(i->itemid);
        ObjectGuid newitemGUID = ObjectGuid::Create<HighGuid::Item>(sObjectMgr->GetGenerator<HighGuid::Item>().Generate());
        Roll* r = new Roll(newitemGUID, *i, lootedObject->GetMap()->IsRaid());

        for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
        {
            Player* playerToRoll = itr->GetSource();
            if (!playerToRoll || !playerToRoll->GetSession())
                continue;

            bool canLoot = playerToRoll->IsAtLootRewardDistance(lootedObject);
            if (!canLoot && !lootedObject->GetAllowedLooters().empty())
                canLoot = lootedObject->HasAllowedLooter(playerToRoll->GetGUID());

            if (canLoot)
            {
                r->totalPlayersRolling++;

                RollVote vote = NOT_EMITED_YET;
                if (playerToRoll->GetPassOnGroupLoot() || !CanRollOnItem(*i, playerToRoll, loot, itemSlot))
                {
                    vote = PASS;
                    ++r->totalPass;
                }
                else if (playerToRoll->CanRollNeedForItem(item) != EQUIP_ERR_OK)
                    r->DisallowNeed(playerToRoll->GetGUID());

                r->playerVote[playerToRoll->GetGUID()] = vote;
            }
        }

        if (r->totalPlayersRolling > 0)
        {
            r->setLoot(loot);
            r->itemSlot = itemSlot;

            StartLootRoll(r, *i, lootedObject);
        }
        else
            delete r;
    }
}

bool Group::IsMasterLootCandidate(Player const* player, WorldObject const* lootSource) const
{
    if (!player || !lootSource || !player->IsInWorld() || player->GetGroup() != this)
        return false;

    if (player->IsAtLootRewardDistance(lootSource))
        return true;

    return !lootSource->GetAllowedLooters().empty() && lootSource->HasAllowedLooter(player->GetGUID());
}

void Group::SendMasterLootList(Player* player, WorldObject const* lootedObject) const
{
    if (!player || !lootedObject)
        return;

    WorldPacket data = BuildMasterLootListPacket(CollectMasterLootCandidates(this, lootedObject));
    player->SendDirectMessage(&data);
}

void Group::MasterLoot(Loot* loot, WorldObject* pLootedObject)
{
    LOG_DEBUG("network", "Group::MasterLoot (SMSG_LOOT_MASTER_LIST, 330)");

    for (std::vector<LootItem>::iterator i = loot->items.begin(); i != loot->items.end(); ++i)
    {
        if (i->freeforall)
            continue;

        i->is_blocked = !i->is_underthreshold;
    }

    for (std::vector<LootItem>::iterator i = loot->quest_items.begin(); i != loot->quest_items.end(); ++i)
    {
        if (!i->follow_loot_rules)
            continue;

        i->is_blocked = !i->is_underthreshold;
    }

    std::vector<Player*> looters = CollectMasterLootCandidates(this, pLootedObject);
    WorldPacket data = BuildMasterLootListPacket(looters);

    for (Player* looter : looters)
        looter->SendDirectMessage(&data);
}

bool Group::CountRollVote(ObjectGuid playerGUID, ObjectGuid Guid, uint8 Choice, Optional<uint32> itemSlot)
{
    Rolls::iterator rollI = GetRoll(Guid, playerGUID, itemSlot);
    if (rollI == RollId.end())
        return false;

    Roll* roll = *rollI;

    Roll::PlayerVote::iterator itr = roll->playerVote.find(playerGUID);
    // this condition means that player joins to the party after roll begins
    if (itr == roll->playerVote.end() || itr->second != NOT_EMITED_YET)
        return false;

    if (!roll->IsVoteAllowed(playerGUID, Choice))
        return false;

    if (Loot* loot = roll->getLoot(); loot && loot->items.empty() && loot->quest_items.empty())
        return false;

    switch (Choice)
    {
        case ROLL_PASS:                                     // Player choose pass
            SendLootRoll(roll->lootedGUID, playerGUID, 128, ROLL_PASS, *roll);
            ++roll->totalPass;
            itr->second = PASS;
            break;
        case ROLL_NEED:                                     // player choose Need
            SendLootRoll(roll->lootedGUID, playerGUID, 0, 0, *roll);
            ++roll->totalNeed;
            itr->second = NEED;
            break;
        case ROLL_GREED:                                    // player choose Greed
            SendLootRoll(roll->lootedGUID, playerGUID, 128, ROLL_GREED, *roll);
            ++roll->totalGreed;
            itr->second = GREED;
            break;
        case ROLL_DISENCHANT:                               // player choose Disenchant
            SendLootRoll(roll->lootedGUID, playerGUID, 128, ROLL_DISENCHANT, *roll);
            ++roll->totalGreed;
            itr->second = DISENCHANT;
            break;
    }

    if (roll->totalPass + roll->totalNeed + roll->totalGreed >= roll->totalPlayersRolling)
        CountTheRoll(rollI);

    return true;
}

void Group::FinishRollOnTimeout(Rolls::iterator itr)
{
    Roll* roll = *itr;
    if (roll->isValid())
    {
        for (auto& [playerGuid, vote] : roll->playerVote)
        {
            if (vote != NOT_EMITED_YET)
                continue;

            vote = PASS;
            ++roll->totalPass;
            SendLootRoll(roll->lootedGUID, playerGuid, 128, ROLL_PASS, *roll);
        }
    }

    CountTheRoll(itr);
}

void Group::UpdateLootRolls(uint32 diff)
{
    // Tick in its own pass: the settle loop below restarts after each erase and would tick some rolls twice
    for (Roll* roll : RollId)
        roll->UpdateTimeout(diff);

    for (Rolls::iterator itr = RollId.begin(); itr != RollId.end();)
    {
        if (!(*itr)->isValid() || (*itr)->IsTimedOut())
        {
            FinishRollOnTimeout(itr);
            itr = RollId.begin();
        }
        else
            ++itr;
    }
}

//called when roll timer expires
void Group::EndRoll(Loot* pLoot)
{
    for (Rolls::iterator itr = RollId.begin(); itr != RollId.end();)
    {
        if ((*itr)->getLoot() == pLoot)
        {
            FinishRollOnTimeout(itr);
            itr = RollId.begin();
        }
        else
            ++itr;
    }
}

void Group::EndRoll(ObjectGuid lootSourceGuid)
{
    for (Rolls::iterator itr = RollId.begin(); itr != RollId.end();)
    {
        Loot* loot = (*itr)->getLoot();
        if (!loot || loot->sourceWorldObjectGUID == lootSourceGuid)
        {
            FinishRollOnTimeout(itr);
            itr = RollId.begin();
        }
        else
            ++itr;
    }
}

void Group::RemovePlayerFromRolls(ObjectGuid guid)
{
    for (Rolls::iterator it = RollId.begin(); it != RollId.end();)
    {
        Roll* roll = *it;
        Roll::PlayerVote::iterator itr2 = roll->playerVote.find(guid);
        if (itr2 == roll->playerVote.end())
        {
            ++it;
            continue;
        }

        Loot* loot = roll->getLoot();
        bool const hasItems = loot && (!loot->items.empty() || !loot->quest_items.empty());

        // Keep the leaver in the roll as passed so the end of the roll still reaches them
        switch (itr2->second)
        {
            case NOT_EMITED_YET:
                itr2->second = PASS;
                ++roll->totalPass;
                if (hasItems)
                    SendLootRoll(roll->lootedGUID, guid, 128, ROLL_PASS, *roll);

                break;
            case NEED:
                --roll->totalNeed;
                itr2->second = PASS;
                ++roll->totalPass;
                break;
            case GREED:
            case DISENCHANT:
                --roll->totalGreed;
                itr2->second = PASS;
                ++roll->totalPass;
                break;
            case PASS:
                break;
            case NOT_VALID:
                ++it;
                continue;
        }

        if (!loot || (hasItems && roll->totalPass + roll->totalNeed + roll->totalGreed >= roll->totalPlayersRolling))
        {
            CountTheRoll(it);
            it = RollId.begin();
        }
        else
            ++it;
    }
}

void Group::CountTheRoll(Rolls::iterator rollI)
{
    Roll* roll = *rollI;
    if (!roll->isValid())                                   // is loot already deleted ?
    {
        RollId.erase(rollI);
        delete roll;
        return;
    }

    //end of the roll
    if (roll->totalNeed > 0)
    {
        if (!roll->playerVote.empty())
        {
            uint8 maxresul = 0;
            uint32 tiedPlayers = 0;
            ObjectGuid maxguid; // pussywizard: start with 0 >_>
            Player* player = nullptr;

            for (Roll::PlayerVote::const_iterator itr = roll->playerVote.begin(); itr != roll->playerVote.end(); ++itr)
            {
                if (itr->second != NEED)
                    continue;

                player = ObjectAccessor::FindPlayer(itr->first);
                if (!player)
                {
                    --roll->totalNeed;
                    continue;
                }

                uint8 randomN = urand(1, 100);
                SendLootRoll(roll->lootedGUID, itr->first, randomN, ROLL_NEED, *roll);
                if (TakesRollLead(randomN, maxresul, tiedPlayers))
                {
                    maxguid  = itr->first;
                    maxresul = randomN;
                }
            }

            if (maxguid) // pussywizard: added condition
            {
                SendLootRollWon(roll->lootedGUID, maxguid, maxresul, ROLL_NEED, *roll);
                player = ObjectAccessor::FindPlayer(maxguid);

                if (player)
                {
                    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_ROLL_NEED_ON_LOOT, roll->itemid, maxresul);

                    ItemPosCountVec dest;
                    LootItem* item = &(roll->itemSlot >= roll->getLoot()->items.size() ? roll->getLoot()->quest_items[roll->itemSlot - roll->getLoot()->items.size()] : roll->getLoot()->items[roll->itemSlot]);
                    InventoryResult msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, roll->itemid, item->count);
                    if (msg == EQUIP_ERR_OK)
                    {
                        item->is_looted = true;
                        NotifyRolledItemRemoved(*roll, *roll->getLoot());
                        roll->getLoot()->LowerUnlootedCount(*item);
                        AllowedLooterSet looters = item->GetAllowedLooters();
                        Item* _item = player->StoreNewItem(dest, roll->itemid, true, item->randomPropertyId, looters);
                        if (_item)
                        {
                            player->SendNewItem(_item, item->count, false, false, true);
                            sScriptMgr->OnPlayerGroupRollRewardItem(player, _item, item->count, NEED, roll);
                        }
                        player->UpdateLootAchievements(item, roll->getLoot());
                    }
                    else
                    {
                        if (ShouldMailRollWonItem(this, roll, msg))
                        {
                            item->is_looted = true;
                            NotifyRolledItemRemoved(*roll, *roll->getLoot());
                            roll->getLoot()->LowerUnlootedCount(*item);
                            player->SendEquipError(msg, nullptr, nullptr, roll->itemid);
                            SendRollWonItemViaMail(player, item, roll->itemid);
                        }
                        else
                        {
                            item->is_blocked = false;
                            item->rollWinnerGUID = player->GetGUID();
                            player->SendEquipError(msg, nullptr, nullptr, roll->itemid);
                        }
                    }
                }
            }
            else
                roll->totalNeed = 0;
        }
    }
    if (roll->totalNeed == 0 && roll->totalGreed > 0) // if (roll->totalNeed == 0 && ...), not else if, because totalNeed can be decremented above when a needing player is offline
    {
        if (!roll->playerVote.empty())
        {
            uint8 maxresul = 0;
            uint32 tiedPlayers = 0;
            ObjectGuid maxguid; // pussywizard: start with 0
            Player* player = nullptr;
            RollVote rollvote = NOT_VALID;

            Roll::PlayerVote::iterator itr;
            for (itr = roll->playerVote.begin(); itr != roll->playerVote.end(); ++itr)
            {
                if (itr->second != GREED && itr->second != DISENCHANT)
                    continue;

                player = ObjectAccessor::FindPlayer(itr->first);
                if (!player)
                {
                    --roll->totalGreed;
                    continue;
                }

                uint8 randomN = urand(1, 100);
                SendLootRoll(roll->lootedGUID, itr->first, randomN, itr->second, *roll);
                if (TakesRollLead(randomN, maxresul, tiedPlayers))
                {
                    maxguid  = itr->first;
                    maxresul = randomN;
                    rollvote = itr->second;
                }
            }

            if (maxguid) // pussywizard: added condition
            {
                SendLootRollWon(roll->lootedGUID, maxguid, maxresul, rollvote, *roll);
                player = ObjectAccessor::FindPlayer(maxguid);

                if (player)
                {
                    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_ROLL_GREED_ON_LOOT, roll->itemid, maxresul);

                    LootItem* item = &(roll->itemSlot >= roll->getLoot()->items.size() ? roll->getLoot()->quest_items[roll->itemSlot - roll->getLoot()->items.size()] : roll->getLoot()->items[roll->itemSlot]);

                    if (rollvote == GREED)
                    {
                        ItemPosCountVec dest;
                        InventoryResult msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, roll->itemid, item->count);
                        if (msg == EQUIP_ERR_OK)
                        {
                            item->is_looted = true;
                            NotifyRolledItemRemoved(*roll, *roll->getLoot());
                            roll->getLoot()->LowerUnlootedCount(*item);
                            AllowedLooterSet looters = item->GetAllowedLooters();
                            Item* _item = player->StoreNewItem(dest, roll->itemid, true, item->randomPropertyId, looters);
                            if (_item)
                            {
                                player->SendNewItem(_item, item->count, false, false, true);
                                sScriptMgr->OnPlayerGroupRollRewardItem(player, _item, item->count, GREED, roll);
                            }
                            player->UpdateLootAchievements(item, roll->getLoot());
                        }
                        else
                        {
                            if (ShouldMailRollWonItem(this, roll, msg))
                            {
                                item->is_looted = true;
                                NotifyRolledItemRemoved(*roll, *roll->getLoot());
                                roll->getLoot()->LowerUnlootedCount(*item);
                                player->SendEquipError(msg, nullptr, nullptr, roll->itemid);
                                SendRollWonItemViaMail(player, item, roll->itemid);
                            }
                            else
                            {
                                item->is_blocked = false;
                                item->rollWinnerGUID = player->GetGUID();
                                player->SendEquipError(msg, nullptr, nullptr, roll->itemid);
                            }
                        }
                    }
                    else if (rollvote == DISENCHANT)
                    {
                        item->is_looted = true;
                        NotifyRolledItemRemoved(*roll, *roll->getLoot());
                        roll->getLoot()->LowerUnlootedCount(*item);
                        ItemTemplate const* pProto = sObjectMgr->GetItemTemplate(roll->itemid);
                        player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_CAST_SPELL, 13262); // Disenchant

                        Loot loot;
                        loot.FillLoot(pProto->DisenchantID, LootTemplates_Disenchant, player, true);

                        uint32 maxSlot = loot.GetMaxSlotInLootFor(player);
                        for (uint32 i = 0; i < maxSlot; ++i)
                        {
                            LootItem* lootItem = loot.LootItemInSlot(i, player);
                            if (!lootItem)
                                continue;

                            // Check space per material so enchanting bags and partial stacks work
                            ItemPosCountVec dest;
                            InventoryResult msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest,
                                lootItem->itemid, lootItem->count);
                            if (msg == EQUIP_ERR_OK)
                            {
                                Item* pItem = player->StoreNewItem(dest, lootItem->itemid, true,
                                    lootItem->randomPropertyId);
                                player->SendNewItem(pItem, lootItem->count, false, false, true);
                            }
                            else
                            {
                                player->SendEquipError(msg, nullptr, nullptr, lootItem->itemid);
                                player->SendItemRetrievalMail(lootItem->itemid, lootItem->count);
                            }
                        }
                    }
                }
            }
            else
                roll->totalGreed = 0;
        }
    }
    if (roll->totalNeed == 0 && roll->totalGreed == 0) // if, not else, because the totals can be decremented above when a rolling player is offline
    {
        SendLootAllPassed(*roll);

        // remove is_blocked so that the item is lootable by all players
        LootItem* item = &(roll->itemSlot >= roll->getLoot()->items.size() ? roll->getLoot()->quest_items[roll->itemSlot - roll->getLoot()->items.size()] : roll->getLoot()->items[roll->itemSlot]);
        if (item)
            item->is_blocked = false;
    }

    Loot* loot = roll->getLoot();
    if (loot)
        loot->UncountUnlistedItem(roll->itemSlot,
            m_lootMethod == MASTER_LOOT ? ObjectAccessor::FindPlayer(m_masterLooterGuid) : nullptr);

    if (loot && loot->sourceGameObject)
    {
        loot->CountItemsForGroup(this, loot->sourceGameObject);

        GameObjectTemplate const* goInfo = loot->sourceGameObject->GetGOInfo();
        if (loot->isLooted() && goInfo && goInfo->type == GAMEOBJECT_TYPE_CHEST)
        {
            // Deactivate chest if the last item was rolled in group
            loot->sourceGameObject->SetLootState(GO_JUST_DEACTIVATED);
        }
    }
    else if (loot && loot->loot_type == LOOT_CORPSE && loot->isLooted())
        loot->FinishedByRoll = true;

    RollId.erase(rollI);
    delete roll;
}

void Group::SetTargetIcon(uint8 id, ObjectGuid whoGuid, ObjectGuid targetGuid)
{
    if (id >= TARGETICONCOUNT)
        return;

    // clean other icons
    if (targetGuid)
        for (int i = 0; i < TARGETICONCOUNT; ++i)
            if (m_targetIcons[i] == targetGuid)
                SetTargetIcon(i, ObjectGuid::Empty, ObjectGuid::Empty);

    m_targetIcons[id] = targetGuid;

    WorldPacket data(MSG_RAID_TARGET_UPDATE, (1 + 8 + 1 + 8));
    data << uint8(0);                                       // set targets
    data << whoGuid;
    data << uint8(id);
    data << targetGuid;
    BroadcastPacket(&data, true);
}

void Group::SendTargetIconList(WorldSession* session)
{
    if (!session)
        return;

    WorldPacket data(MSG_RAID_TARGET_UPDATE, (1 + TARGETICONCOUNT * 9));
    data << uint8(1);                                       // list targets

    for (uint8 i = 0; i < TARGETICONCOUNT; ++i)
    {
        if (!m_targetIcons[i])
            continue;

        data << uint8(i);
        data << m_targetIcons[i];
    }

    session->SendPacket(&data);
}

namespace
{
    void WriteGroupListHeader(WorldPacket& data, uint8 groupType, Group::MemberSlot const& slot,
        bool lfgGroup, uint8 lfgStatus, uint32 lfgDungeon, ObjectGuid groupGuid, uint32 counter,
        uint32 otherMemberCount)
    {
        data << uint8(groupType);                           // group type (flags in 3.3)
        data << uint8(slot.group);
        data << uint8(slot.flags);
        data << uint8(slot.roles);
        if (lfgGroup)
        {
            data << uint8(lfgStatus);                       // FIXME - Dungeon save status? 2 = done
            data << uint32(lfgDungeon);
        }

        data << groupGuid;
        data << uint32(counter);                            // 3.3, value increases every time this packet gets sent
        data << uint32(otherMemberCount);
    }

    void WriteGroupListTrailer(WorldPacket& data, ObjectGuid leaderGuid, uint32 otherMemberCount,
        LootMethod lootMethod, ObjectGuid masterLooterGuid, ItemQualities lootThreshold,
        Difficulty dungeonDifficulty, Difficulty raidDifficulty)
    {
        data << leaderGuid;                                 // leader guid

        if (otherMemberCount)
        {
            data << uint8(lootMethod);                      // loot method

            if (lootMethod == MASTER_LOOT)
                data << masterLooterGuid;                   // master looter guid
            else
                data << uint64(0);                          // looter guid

            data << uint8(lootThreshold);                   // loot threshold
            data << uint8(dungeonDifficulty);               // Dungeon Difficulty
            data << uint8(raidDifficulty);                  // Raid Difficulty
            // 3.3 Dynamic Raid Difficulty - 0 normal/1 heroic
            data << uint8(raidDifficulty >= RAID_DIFFICULTY_10MAN_HEROIC);
        }
    }
}

void Group::SendUpdate()
{
    if (sToCloud9Sidecar->ClusterModeEnabled() && !this->isBFGroup() && !this->isBGGroup())
    {
        // Group service responsible for sending these updates.
        return;
    }

    std::size_t const memberCount = m_memberSlots.size();
    if (!memberCount)
        return;

    struct ResolvedMember
    {
        MemberSlot const* slot;
        Player* player;
        uint8 onlineState;
    };

    std::vector<ResolvedMember> resolved;
    resolved.reserve(memberCount);

    uint8 const pvpFlag = (isBGGroup() || isBFGroup()) ? MEMBER_STATUS_PVP : 0;
    bool hasRecipient = false;
    {
        std::shared_lock<std::shared_mutex> lock(*HashMapHolder<Player>::GetLock());
        HashMapHolder<Player>::MapType const& players = ObjectAccessor::GetPlayers();
        for (MemberSlot const& slot : m_memberSlots)
        {
            auto itr = players.find(slot.guid);
            Player* member = (itr != players.end()) ? itr->second : nullptr;
            if (member && member->GetGroup() == this)
                hasRecipient = true;

            uint8 onlineState = (member && !member->GetSession()->PlayerLogout())
                ? MEMBER_STATUS_ONLINE
                : MEMBER_STATUS_OFFLINE;
            resolved.push_back({ &slot, member, static_cast<uint8>(onlineState | pvpFlag) });
        }
    }

    if (!hasRecipient)
        return;

    bool const lfgGroup = isLFGGroup();
    uint8 const lfgStatus = lfgGroup
        ? (sLFGMgr->GetState(m_guid) == lfg::LFG_STATE_FINISHED_DUNGEON ? 2 : 0)
        : 0;
    uint32 const lfgDungeon = lfgGroup ? sLFGMgr->GetDungeon(m_guid) : 0;
    uint32 const otherMemberCount = static_cast<uint32>(memberCount - 1);

    ByteBuffer memberRecords;
    std::vector<std::size_t> memberOffsets;
    if (memberCount > 1)
    {
        memberOffsets.reserve(memberCount + 1);
        memberRecords.reserve(memberCount * (13 + 8 + 1 + 1 + 1 + 1));
        for (ResolvedMember const& member : resolved)
        {
            memberOffsets.push_back(memberRecords.wpos());
            memberRecords << member.slot->name;
            memberRecords << member.slot->guid;
            memberRecords << uint8(member.onlineState);
            memberRecords << uint8(member.slot->group);
            memberRecords << uint8(member.slot->flags);
            memberRecords << uint8(member.slot->roles);
        }

        memberOffsets.push_back(memberRecords.wpos());
    }

    std::size_t const maxPacketSize = 1 + 1 + 1 + 1 + (lfgGroup ? 5 : 0) + 8 + 4 + 4
        + memberRecords.size() + 8 + (memberCount > 1 ? 1 + 8 + 1 + 1 + 1 + 1 : 0);
    WorldPacket data(SMSG_GROUP_LIST, maxPacketSize);

    for (std::size_t i = 0; i < memberCount; ++i)
    {
        Player* player = resolved[i].player;
        if (!player || player->GetGroup() != this)
            continue;

        data.clear();
        WriteGroupListHeader(data, m_groupType, *resolved[i].slot, lfgGroup, lfgStatus, lfgDungeon,
            m_guid, m_counter++, otherMemberCount);

        if (memberCount > 1)
        {
            std::size_t const startOffset = memberOffsets[i];
            std::size_t const endOffset = memberOffsets[i + 1];
            if (startOffset > 0)
                data.append(memberRecords.contents(), startOffset);

            if (endOffset < memberRecords.size())
                data.append(memberRecords.contents() + endOffset, memberRecords.size() - endOffset);
        }

        WriteGroupListTrailer(data, m_leaderGuid, otherMemberCount, m_lootMethod, m_masterLooterGuid,
            m_lootThreshold, m_dungeonDifficulty, m_raidDifficulty);

        player->SendDirectMessage(&data);
    }
}

void Group::SendUpdateToPlayer(ObjectGuid playerGUID, MemberSlot* slot)
{
    Player* player = nullptr;
    std::vector<uint8> onlineStates;
    uint8 const pvpFlag = (isBGGroup() || isBFGroup()) ? MEMBER_STATUS_PVP : 0;

    {
        std::shared_lock<std::shared_mutex> lock(*HashMapHolder<Player>::GetLock());
        HashMapHolder<Player>::MapType const& players = ObjectAccessor::GetPlayers();

        auto playerItr = players.find(playerGUID);
        if (playerItr == players.end())
            return;

        player = playerItr->second;
        if (!player || player->GetGroup() != this)
            return;

        // if MemberSlot wasn't provided
        if (!slot)
        {
            member_witerator witr = _getMemberWSlot(playerGUID);

            if (witr == m_memberSlots.end()) // if there is no MemberSlot for such a player
                return;

            slot = &(*witr);
        }

        onlineStates.reserve(m_memberSlots.size());
        for (MemberSlot const& memberSlot : m_memberSlots)
        {
            if (slot->guid == memberSlot.guid)
            {
                onlineStates.push_back(0);
                continue;
            }

            auto memberItr = players.find(memberSlot.guid);
            Player* member = (memberItr != players.end()) ? memberItr->second : nullptr;
            uint8 onlineState = (member && !member->GetSession()->PlayerLogout())
                ? MEMBER_STATUS_ONLINE
                : MEMBER_STATUS_OFFLINE;
            onlineStates.push_back(static_cast<uint8>(onlineState | pvpFlag));
        }
    }

    uint32 const otherMemberCount = GetMembersCount() - 1;
    bool const lfgGroup = isLFGGroup();
    uint8 const lfgStatus = lfgGroup
        ? (sLFGMgr->GetState(m_guid) == lfg::LFG_STATE_FINISHED_DUNGEON ? 2 : 0)
        : 0;
    uint32 const lfgDungeon = lfgGroup ? sLFGMgr->GetDungeon(m_guid) : 0;

    WorldPacket data(SMSG_GROUP_LIST,
        1 + 1 + 1 + 1 + (lfgGroup ? 5 : 0) + 8 + 4 + 4 + otherMemberCount * (13 + 8 + 1 + 1 + 1 + 1)
        + 8 + (otherMemberCount ? 1 + 8 + 1 + 1 + 1 + 1 : 0));
    WriteGroupListHeader(data, m_groupType, *slot, lfgGroup, lfgStatus, lfgDungeon,
        m_guid, m_counter++, otherMemberCount);

    std::size_t idx = 0;
    for (member_citerator citr = m_memberSlots.begin(); citr != m_memberSlots.end(); ++citr, ++idx)
    {
        if (slot->guid == citr->guid)
            continue;

        data << citr->name;
        data << citr->guid;                             // guid
        data << uint8(onlineStates[idx]);               // online-state
        data << uint8(citr->group);                     // groupid
        data << uint8(citr->flags);                     // See enum GroupMemberFlags
        data << uint8(citr->roles);                     // Lfg Roles
    }

    WriteGroupListTrailer(data, m_leaderGuid, otherMemberCount, m_lootMethod, m_masterLooterGuid,
        m_lootThreshold, m_dungeonDifficulty, m_raidDifficulty);

    player->SendDirectMessage(&data);
}

void Group::UpdatePlayerOutOfRange(Player* player)
{
    if (!player || !player->IsInWorld() || player->GetGroupUpdateFlag() == GROUP_UPDATE_FLAG_NONE)
        return;

    WorldPacket data;
    bool packetBuilt = false;

    for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
    {
        Player* member = itr->GetSource();
        if (member && member != player &&
            (!member->IsInMap(player) || !member->IsWithinDist(player, member->GetSightRange(player), false)))
        {
            if (!packetBuilt)
            {
                player->GetSession()->BuildPartyMemberStatsChangedPacket(player, &data);
                packetBuilt = true;
            }

            member->SendDirectMessage(&data);
        }
    }

    if (!packetBuilt)
        SyncSentPartyAuras(player);
}

void Group::BroadcastPacket(WorldPacket const* packet, bool ignorePlayersInBGRaid, int group, ObjectGuid ignore)
{
    for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
    {
        Player* player = itr->GetSource();
        if (!player || (ignore && player->GetGUID() == ignore) || (ignorePlayersInBGRaid && player->GetGroup() != this))
            continue;

        if (group == -1 || itr->getSubGroup() == group)
            player->SendDirectMessage(packet);
    }
}

void Group::BroadcastReadyCheck(WorldPacket const* packet)
{
    for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
    {
        Player* player = itr->GetSource();
        if (player && player->GetGroup() == this)
            if (IsLeader(player->GetGUID()) || IsAssistant(player->GetGUID()))
                player->SendDirectMessage(packet);
    }
}

void Group::OfflineReadyCheck()
{
    for (member_citerator citr = m_memberSlots.begin(); citr != m_memberSlots.end(); ++citr)
    {
        Player* player = ObjectAccessor::FindConnectedPlayer(citr->guid);
        if (!player)
        {
            WorldPacket data(MSG_RAID_READY_CHECK_CONFIRM, 9);
            data << citr->guid;
            data << uint8(0);
            BroadcastReadyCheck(&data);
        }
    }
}

bool Group::SameSubGroup(Player const* member1, Player const* member2) const
{
    if (!member1 || !member2)
        return false;

    if (member1->GetGroup() != this || member2->GetGroup() != this)
        return false;
    else
        return member1->GetSubGroup() == member2->GetSubGroup();
}

Player* Group::ChangeMemberSubGroup(member_witerator slot, uint8 group, CharacterDatabaseTransaction trans)
{
    uint8 prevSubGroup = slot->group;

    // Update the player slot with the new sub group setting
    slot->group = group;

    // Increase the counter of the new sub group..
    SubGroupCounterIncrease(group);

    // ..and decrease the counter of the previous one
    SubGroupCounterDecrease(prevSubGroup);

    // Preserve new sub group in database for non-BG/BF groups
    if (!isBGGroup() && !isBFGroup())
    {
        CharacterDatabasePreparedStatement* stmt =
            CharacterDatabase.GetPreparedStatement(CHAR_UPD_GROUP_MEMBER_SUBGROUP);

        stmt->SetData(0, group);
        stmt->SetData(1, slot->guid.GetCounter());

        CharacterDatabase.ExecuteOrAppend(trans, stmt);
    }

    // In case the moved player is online, update the player object with the new sub group references
    if (Player* player = ObjectAccessor::FindConnectedPlayer(slot->guid))
    {
        if (player->GetGroup() == this)
        {
            player->GetGroupRef().setSubGroup(group);
            return player;
        }

        // If player is in a BG raid, their normal raid is stored in m_originalGroup
        player->GetOriginalGroupRef().setSubGroup(group);
    }

    return nullptr;
}

// Allows setting sub groups both for online or offline members
void Group::ChangeMembersGroup(ObjectGuid guid, uint8 group)
{
    // Only raid groups have sub groups
    if (!isRaidGroup() || group >= MAX_RAID_SUBGROUPS)
        return;

    // Check if player is really in the raid
    member_witerator slot = _getMemberWSlot(guid);
    if (slot == m_memberSlots.end())
        return;

    // Abort if the player is already in the target sub group
    if (slot->group == group)
        return;

    if (Player* player = ChangeMemberSubGroup(slot, group))
        player->UpdateGroupVisibility();

    // Broadcast the changes to the group
    SendUpdate();
}

void Group::SwapMembersGroup(ObjectGuid guid1, ObjectGuid guid2)
{
    if (!isRaidGroup())
        return;

    member_witerator slot1 = _getMemberWSlot(guid1);
    member_witerator slot2 = _getMemberWSlot(guid2);
    if (slot1 == m_memberSlots.end() || slot2 == m_memberSlots.end())
        return;

    uint8 group1 = slot1->group;
    uint8 group2 = slot2->group;
    if (group1 == group2 || group1 >= MAX_RAID_SUBGROUPS || group2 >= MAX_RAID_SUBGROUPS)
        return;

    CharacterDatabaseTransaction trans;
    if (!isBGGroup() && !isBFGroup())
        trans = CharacterDatabase.BeginTransaction();

    Player* player1 = ChangeMemberSubGroup(slot1, group2, trans);
    Player* player2 = ChangeMemberSubGroup(slot2, group1, trans);

    if (trans)
        CharacterDatabase.CommitTransaction(trans);

    if (player1)
        player1->UpdateGroupVisibility();

    if (player2)
        player2->UpdateGroupVisibility();

    SendUpdate();
}

// Retrieve the next Round-Roubin player for the group
//
// No update done if loot method is FFA.
//
// If the RR player is not yet set for the group, the first group member becomes the round-robin player.
// If the RR player is set, the next player in group becomes the round-robin player.
//
// If ifneed is true,
//      the current RR player is checked to be near the looted object.
//      if yes, no update done.
//      if not, he loses his turn.
void Group::UpdateLooterGuid(WorldObject* pLootedObject, bool ifneed)
{
    // round robin style looting applies for all low
    // quality items in each loot method except free for all
    if (GetLootMethod() == FREE_FOR_ALL)
        return;

    ObjectGuid oldLooterGUID = GetLooterGuid();
    member_citerator guid_itr = _getMemberCSlot(oldLooterGUID);
    if (guid_itr != m_memberSlots.end())
    {
        if (ifneed)
        {
            // not update if only update if need and ok
            Player* looter = ObjectAccessor::FindPlayer(guid_itr->guid);
            if (looter && looter->IsAtLootRewardDistance(pLootedObject))
                return;
        }
        ++guid_itr;
    }

    // search next after current
    Player* pNewLooter = nullptr;
    for (member_citerator itr = guid_itr; itr != m_memberSlots.end(); ++itr)
    {
        if (Player* player = ObjectAccessor::FindPlayer(itr->guid))
            if (player->IsAtLootRewardDistance(pLootedObject))
            {
                pNewLooter = player;
                break;
            }
    }

    if (!pNewLooter)
    {
        // search from start
        for (member_citerator itr = m_memberSlots.begin(); itr != guid_itr; ++itr)
        {
            if (Player* player = ObjectAccessor::FindPlayer(itr->guid))
                if (player->IsAtLootRewardDistance(pLootedObject))
                {
                    pNewLooter = player;
                    break;
                }
        }
    }

    if (pNewLooter)
    {
        if (oldLooterGUID != pNewLooter->GetGUID())
        {
            SetLooterGuid(pNewLooter->GetGUID());
            SendUpdate();
        }
    }
    else
    {
        SetLooterGuid(ObjectGuid::Empty);
        SendUpdate();
    }
}

GroupJoinBattlegroundResult Group::CanJoinBattlegroundQueue(Battleground const* bgTemplate,
    BattlegroundQueueTypeId bgQueueTypeId, uint32 MinPlayerCount, uint32 /*MaxPlayerCount*/, bool isRated,
    uint32 arenaSlot, ObjectGuid* blockerGuid /*= nullptr*/)
{
    auto fail = [blockerGuid](GroupJoinBattlegroundResult result, ObjectGuid guid)
    {
        if (blockerGuid)
            *blockerGuid = guid;

        return result;
    };

    if (blockerGuid)
        *blockerGuid = ObjectGuid::Empty;

    // check if this group is LFG group
    if (isLFGGroup())
        return ERR_LFG_CANT_USE_BATTLEGROUND;

    BattlemasterListEntry const* bgEntry = sBattlemasterListStore.LookupEntry(bgTemplate->GetBgTypeID());
    if (!bgEntry)
        return ERR_GROUP_JOIN_BATTLEGROUND_FAIL;

    // too many players in the group
    if (GetMembersCount() > bgEntry->maxGroupSize)
        return ERR_BATTLEGROUND_NONE;

    // get a player as reference, to compare other players' stats to (arena team id, level bracket, etc.)
    Player* reference = GetFirstMember()->GetSource();
    if (!reference)
        return ERR_BATTLEGROUND_JOIN_FAILED;

    PvPDifficultyEntry const* bracketEntry = GetBattlegroundBracketByLevel(bgTemplate->GetMapId(), reference->GetLevel());
    if (!bracketEntry)
        return fail(ERR_BATTLEGROUND_JOIN_FAILED, reference->GetGUID());

    // The member that differs from the leader is the one to name, not the first one of the list
    Player* leader = ObjectAccessor::FindConnectedPlayer(GetLeaderGUID());
    if (!leader || leader->GetGroup() != this)
        leader = reference;

    uint32 arenaTeamId = leader->GetArenaTeamId(arenaSlot);
    TeamId teamId = leader->GetTeamId();

    BattlegroundQueueTypeId bgQueueTypeIdRandom = BattlegroundMgr::BGQueueTypeId(BATTLEGROUND_RB, 0);

    // check every member of the group to be able to join
    uint32 memberscount = 0;
    for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next(), ++memberscount)
    {
        Player* member = itr->GetSource();

        // don't let join with offline members
        if (!member)
            return ERR_BATTLEGROUND_JOIN_FAILED;

        if (!sScriptMgr->CanGroupJoinBattlegroundQueue(this, member, bgTemplate, MinPlayerCount, isRated, arenaSlot))
            return fail(ERR_BATTLEGROUND_JOIN_FAILED, member->GetGUID());

        // don't allow cross-faction groups to join queue
        if (member->GetTeamId() != teamId && !sWorld->getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GROUP))
            return fail(ERR_BATTLEGROUND_JOIN_TIMED_OUT, member->GetGUID());

        // don't let join rated matches if the arena team id doesn't match
        if (isRated && member->GetArenaTeamId(arenaSlot) != arenaTeamId)
            return fail(ERR_BATTLEGROUND_JOIN_FAILED, member->GetGUID());

        // not in the same battleground level braket, don't let join
        PvPDifficultyEntry const* memberBracketEntry = GetBattlegroundBracketByLevel(bracketEntry->mapId, member->GetLevel());
        if (memberBracketEntry != bracketEntry)
            return ERR_BATTLEGROUND_JOIN_RANGE_INDEX;

        // check for deserter debuff in case not arena queue
        if (bgTemplate->GetBgTypeID() != BATTLEGROUND_AA && !member->CanJoinToBattleground(bgTemplate))
            return ERR_GROUP_JOIN_BATTLEGROUND_DESERTERS;

        // check if someone in party is using dungeon system
        lfg::LfgState lfgState = sLFGMgr->GetState(member->GetGUID());
        if (lfgState > lfg::LFG_STATE_NONE && (lfgState != lfg::LFG_STATE_QUEUED || !sWorld->getBoolConfig(CONFIG_ALLOW_JOIN_BG_AND_LFG)))
            return ERR_LFG_CANT_USE_BATTLEGROUND;

        // pussywizard: prevent joining when any member is in bg/arena
        if (member->InBattleground())
            return fail(ERR_BATTLEGROUND_JOIN_FAILED, member->GetGUID());

        // pussywizard: check for free slot, this is actually ensured before calling this function, but just in case
        if (!member->HasFreeBattlegroundQueueId())
            return ERR_BATTLEGROUND_TOO_MANY_QUEUES;

        // don't let join if someone from the group is already in that bg queue
        if (member->InBattlegroundQueueForBattlegroundQueueType(bgQueueTypeId))
            return fail(ERR_BATTLEGROUND_JOIN_FAILED, member->GetGUID());

        // don't let join if someone from the group is in bg queue random
        if (member->InBattlegroundQueueForBattlegroundQueueType(bgQueueTypeIdRandom))
            return ERR_IN_RANDOM_BG;

        // don't let join to bg queue random if someone from the group is already in bg queue
        if (bgTemplate->GetBgTypeID() == BATTLEGROUND_RB && member->InBattlegroundQueue())
            return ERR_IN_NON_RANDOM_BG;

        // don't let Death Knights join BG queues when they are not allowed to be teleported yet
        if (member->IsClass(CLASS_DEATH_KNIGHT, CLASS_CONTEXT_TELEPORT) && member->GetMapId() == MAP_EBON_HOLD && !member->IsGameMaster() && !member->HasSpell(50977))
            return ERR_GROUP_JOIN_BATTLEGROUND_FAIL;

        if (!member->GetBGAccessByLevel(bgTemplate->GetBgTypeID()))
            return fail(ERR_BATTLEGROUND_JOIN_TIMED_OUT, member->GetGUID());

        if (member->HasPlayerFlag(PLAYER_FLAGS_NO_PLAY_TIME)) // Assumed to only apply to full restriction rather than partial
            return ERR_GROUP_JOIN_BATTLEGROUND_FAIL; // ERR_ARENA_EXPIRED_CAIS does not seem to be a result, so using this error instead
    }

    // for arenas: check party size is proper
    if (bgTemplate->isArena() && memberscount != MinPlayerCount)
        return ERR_ARENA_TEAM_PARTY_SIZE;

    //check against other arena team members
    if (isRated)
    {
        ArenaTeam* arenaTeam = sArenaTeamMgr->GetArenaTeamById(arenaTeamId);
        for (auto const& itr : arenaTeam->GetMembers())
        {
            Player* teamMember = ObjectAccessor::FindConnectedPlayer(itr.Guid);
            //are they online and not a member of this current group?
            if (teamMember && !IsMember(teamMember->GetGUID()))
            {
                //are they already in queue for a rated arena?
                if (teamMember->InBattlegroundQueueForBattlegroundQueueType(bgQueueTypeId))
                {
                    GroupQueueInfo ginfo;
                    BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(bgQueueTypeId);
                    if (queue.GetPlayerGroupInfoData(teamMember->GetGUID(), &ginfo))
                    {
                        if (ginfo.IsRated)
                            return fail(ERR_BATTLEGROUND_JOIN_FAILED, teamMember->GetGUID());
                    }
                }
                //are they currently in an arena match?
                Battleground* bg = teamMember->GetBattleground(false);
                if (bg && bg->isRated() && bg->GetMinPlayersPerTeam() == MinPlayerCount)
                    return fail(ERR_BATTLEGROUND_JOIN_FAILED, teamMember->GetGUID());
            }
        }
    }

    return GroupJoinBattlegroundResult(bgTemplate->GetBgTypeID());
}

void Group::DoMinimapPing(ObjectGuid sourceGuid, float mapX, float mapY)
{
    WorldPackets::Misc::MinimapPing minimapPing;
    minimapPing.SourceGuid = sourceGuid;
    minimapPing.MapX = mapX;
    minimapPing.MapY = mapY;

    BroadcastPacket(minimapPing.Write(), true, -1, sourceGuid);
}

//===================================================
//============== Roll ===============================
//===================================================

void Roll::targetObjectBuildLink()
{
    // called from link()
    getTarget()->addLootValidatorRef(this);
}

void Group::SetDungeonDifficulty(Difficulty difficulty)
{
    m_dungeonDifficulty = difficulty;
    if (!sToCloud9Sidecar->ClusterModeEnabled() && !isBGGroup() && !isBFGroup())
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_GROUP_DIFFICULTY);

        stmt->SetData(0, uint8(m_dungeonDifficulty));
        stmt->SetData(1, GetGUID().GetCounter());

        CharacterDatabase.Execute(stmt);
    }

    for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
    {
        Player* player = itr->GetSource();
        player->SetDungeonDifficulty(difficulty);
        player->SendDungeonDifficulty(true);
    }
}

void Group::SetRaidDifficulty(Difficulty difficulty)
{
    m_raidDifficulty = difficulty;
    if (!sToCloud9Sidecar->ClusterModeEnabled() && !isBGGroup() && !isBFGroup())
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_GROUP_RAID_DIFFICULTY);

        stmt->SetData(0, uint8(m_raidDifficulty));
        stmt->SetData(1, GetGUID().GetCounter());

        CharacterDatabase.Execute(stmt);
    }

    for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
    {
        Player* player = itr->GetSource();
        player->SetRaidDifficulty(difficulty);
        bool isDynamicDifficulty = player->FindMap() && player->GetMap()->GetEntry()->IsDynamicDifficultyMap();
        player->SendRaidDifficulty(!isDynamicDifficulty);
    }
}

void Group::ResetInstances(uint8 method, bool isRaid, Player* leader)
{
    if (isBGGroup() || isBFGroup() || isLFGGroup())
        return;

    // A summon pending into a reset copy can no longer be accepted, so close its popup now
    auto cancelSummonsTo = [this](InstanceSave const* save)
    {
        for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
            if (Player* member = itr->GetSource())
                member->GetMovementMgr().CancelSummonTo(save->GetMapId(), save->GetInstanceId());
    };

    switch (method)
    {
        case INSTANCE_RESET_ALL:
            {
                std::vector<InstanceSave*> toUnbind;
                BoundInstancesMap const& m_boundInstances = sInstanceSaveMgr->PlayerGetBoundInstances(leader->GetGUID(), Difficulty(DUNGEON_DIFFICULTY_NORMAL));
                for (BoundInstancesMap::const_iterator itr = m_boundInstances.begin(); itr != m_boundInstances.end(); ++itr)
                {
                    InstanceSave* instanceSave = itr->second.save;
                    MapEntry const* entry = sMapStore.LookupEntry(itr->first);
                    if (!entry || entry->IsRaid() || !instanceSave->CanReset())
                        continue;

                    // A member who is saved to it and offline, or on the way in, keeps the instance from being reset
                    Optional<InstanceResetFailureReason> memberFailure;
                    for (MemberSlot const& slot : m_memberSlots)
                    {
                        Player const* member = ObjectAccessor::FindConnectedPlayer(slot.guid);
                        if (!member)
                        {
                            InstancePlayerBind const* bind = sInstanceSaveMgr->PlayerGetBoundInstance(slot.guid,
                                instanceSave->GetMapId(), instanceSave->GetDifficulty());
                            if (bind && bind->save == instanceSave)
                            {
                                memberFailure = INSTANCE_RESET_FAILED_OFFLINE;
                                break;
                            }
                        }
                        else if (member->GetMovementMgr().IsBeingTeleportedFar() &&
                                 member->GetMovementMgr().GetTeleportDest().GetMapId() == instanceSave->GetMapId())
                        {
                            // Not when the member goes to another copy of it: a summon is for a certain copy
                            uint32 const destInstanceId = member->GetMovementMgr().GetTeleportDestInstanceId();
                            Difficulty difficulty = member->GetDifficulty(entry->IsRaid());
                            GetDownscaledMapDifficultyData(instanceSave->GetMapId(), difficulty);
                            if (destInstanceId ? destInstanceId == instanceSave->GetInstanceId()
                                : difficulty == instanceSave->GetDifficulty())
                                memberFailure = INSTANCE_RESET_FAILED_ZONING;
                        }
                    }

                    if (memberFailure)
                    {
                        leader->SendResetInstanceFailed(*memberFailure, instanceSave->GetMapId());
                        continue;
                    }

                    Map* map = sMapMgr->FindMap(instanceSave->GetMapId(), instanceSave->GetInstanceId());
                    if (!map || map->ToInstanceMap()->Reset(method))
                    {
                        leader->SendResetInstanceSuccess(instanceSave->GetMapId());
                        cancelSummonsTo(instanceSave);
                        toUnbind.push_back(instanceSave);
                    }
                    else
                    {
                        leader->SendResetInstanceFailed(INSTANCE_RESET_FAILED, instanceSave->GetMapId());
                    }
                }
                for (std::vector<InstanceSave*>::const_iterator itr = toUnbind.begin(); itr != toUnbind.end(); ++itr)
                    sInstanceSaveMgr->UnbindAllFor(*itr);
            }
            break;
        case INSTANCE_RESET_CHANGE_DIFFICULTY:
            {
                std::vector<InstanceSave*> toUnbind;
                BoundInstancesMap const& m_boundInstances = sInstanceSaveMgr->PlayerGetBoundInstances(leader->GetGUID(), leader->GetDifficulty(isRaid));
                for (BoundInstancesMap::const_iterator itr = m_boundInstances.begin(); itr != m_boundInstances.end(); ++itr)
                {
                    InstanceSave* instanceSave = itr->second.save;
                    MapEntry const* entry = sMapStore.LookupEntry(itr->first);
                    if (!entry || entry->IsRaid() != isRaid || !instanceSave->CanReset())
                        continue;

                    Map* map = sMapMgr->FindMap(instanceSave->GetMapId(), instanceSave->GetInstanceId());
                    if (!map || map->ToInstanceMap()->Reset(method))
                    {
                        leader->SendResetInstanceSuccess(instanceSave->GetMapId());
                        cancelSummonsTo(instanceSave);
                        toUnbind.push_back(instanceSave);
                    }
                    else
                    {
                        leader->SendResetInstanceFailed(INSTANCE_RESET_FAILED, instanceSave->GetMapId());
                    }
                }
                for (std::vector<InstanceSave*>::const_iterator itr = toUnbind.begin(); itr != toUnbind.end(); ++itr)
                    sInstanceSaveMgr->UnbindAllFor(*itr);
            }
            break;
    }
}

void Group::_homebindIfInstance(Player* player)
{
    if (player && !player->IsGameMaster() && player->FindMap() && sMapStore.LookupEntry(player->GetMapId())->IsDungeon())
        player->m_InstanceValid = false;
}

void Group::_cancelHomebindIfInstance(Player* player)
{
    // if player is reinvited to group and in the instance - cancel homebind timer
    if (!player->FindMap() || !player->FindMap()->IsDungeon())
        return;
    InstancePlayerBind* bind = sInstanceSaveMgr->PlayerGetBoundInstance(player->GetGUID(), player->FindMap()->GetId(), player->GetDifficulty(player->FindMap()->IsRaid()));
    if (bind && bind->save->GetInstanceId() == player->GetInstanceId())
        player->m_InstanceValid = true;
}

void Group::BroadcastGroupUpdate(void)
{
    // FG: HACK: force flags update on group leave - for values update hack
    // -- not very efficient but safe
    for (member_citerator citr = m_memberSlots.begin(); citr != m_memberSlots.end(); ++citr)
    {
        Player* pp = ObjectAccessor::FindPlayer(citr->guid);
        if (pp)
        {
            pp->ForceValuesUpdateAtIndex(UNIT_FIELD_BYTES_2);
            pp->ForceValuesUpdateAtIndex(UNIT_FIELD_FACTIONTEMPLATE);
            LOG_DEBUG("group", "-- Forced group value update for '{}'", pp->GetName());
        }
    }
}

bool Group::CanDisenchant(ItemTemplate const* item) const
{
    if (!item->DisenchantID)
        return false;

    // An item with a required skill of 0 needs an enchanter too
    uint32 const requiredSkill = std::max<uint32>(item->RequiredDisenchantSkill, 1);
    for (GroupReference const* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
        if (Player const* member = itr->GetSource())
            if (member->GetEnchantingSkillValue() >= requiredSkill)
                return true;

    return false;
}

void Group::SetLootMethod(LootMethod method)
{
    m_lootMethod = method;
}

void Group::SetLooterGuid(ObjectGuid guid)
{
    m_looterGuid = guid;
}

void Group::SetMasterLooterGuid(ObjectGuid guid)
{
    m_masterLooterGuid = guid;
}

void Group::SetLootThreshold(ItemQualities threshold)
{
    m_lootThreshold = threshold;
}

void Group::SetLfgRoles(ObjectGuid guid, const uint8 roles)
{
    member_witerator slot = _getMemberWSlot(guid);
    if (slot == m_memberSlots.end())
        return;

    slot->roles = roles;
    SendUpdate();
}

bool Group::IsFull() const
{
    return isRaidGroup() ? (m_memberSlots.size() >= MAXRAIDSIZE) : (m_memberSlots.size() >= MAXGROUPSIZE);
}

bool Group::isLFGGroup(bool restricted /*= false*/) const
{
    bool isLFG = m_groupType & GROUPTYPE_LFG;
    return isLFG && (!restricted || (m_groupType & GROUPTYPE_LFG_RESTRICTED) != 0);
}

bool Group::isRaidGroup() const
{
    return m_groupType & GROUPTYPE_RAID;
}

bool Group::isBGGroup() const
{
    return m_bgGroup != nullptr;
}

bool Group::isBFGroup() const
{
    return m_bfGroup != nullptr;
}

bool Group::IsCreated() const
{
    return GetMembersCount() > 0;
}

GroupType Group::GetGroupType() const
{
    return m_groupType;
}

ObjectGuid Group::GetLeaderGUID() const
{
    return m_leaderGuid;
}

Player* Group::GetLeader()
{
    return ObjectAccessor::FindConnectedPlayer(m_leaderGuid);
}

ObjectGuid Group::GetGUID() const
{
    return m_guid;
}

char const* Group::GetLeaderName() const
{
    return m_leaderName.c_str();
}

LootMethod Group::GetLootMethod() const
{
    return m_lootMethod;
}

ObjectGuid Group::GetLooterGuid() const
{
    return m_looterGuid;
}

ObjectGuid Group::GetMasterLooterGuid() const
{
    return m_masterLooterGuid;
}

ItemQualities Group::GetLootThreshold() const
{
    return m_lootThreshold;
}

bool Group::IsMember(ObjectGuid guid) const
{
    return _getMemberCSlot(guid) != m_memberSlots.end();
}

bool Group::IsLeader(ObjectGuid guid) const
{
    return (GetLeaderGUID() == guid);
}

ObjectGuid Group::GetMemberGUID(std::string const& name)
{
    for (member_citerator itr = m_memberSlots.begin(); itr != m_memberSlots.end(); ++itr)
        if (itr->name == name)
            return itr->guid;

    return ObjectGuid::Empty;
}

bool Group::IsAssistant(ObjectGuid guid) const
{
    member_citerator mslot = _getMemberCSlot(guid);
    if (mslot == m_memberSlots.end())
        return false;
    return mslot->flags & MEMBER_FLAG_ASSISTANT;
}

bool Group::SameSubGroup(ObjectGuid guid1, ObjectGuid guid2) const
{
    member_citerator mslot2 = _getMemberCSlot(guid2);
    if (mslot2 == m_memberSlots.end())
        return false;
    return SameSubGroup(guid1, &*mslot2);
}

bool Group::SameSubGroup(ObjectGuid guid1, MemberSlot const* slot2) const
{
    member_citerator mslot1 = _getMemberCSlot(guid1);
    if (mslot1 == m_memberSlots.end() || !slot2)
        return false;
    return (mslot1->group == slot2->group);
}

bool Group::HasFreeSlotSubGroup(uint8 subgroup) const
{
    return (m_subGroupsCounts && m_subGroupsCounts[subgroup] < MAXGROUPSIZE);
}

uint8 Group::GetMemberGroup(ObjectGuid guid) const
{
    member_citerator mslot = _getMemberCSlot(guid);
    if (mslot == m_memberSlots.end())
        return (MAX_RAID_SUBGROUPS + 1);
    return mslot->group;
}

void Group::SetBattlegroundGroup(Battleground* bg)
{
    m_bgGroup = bg;
}

void Group::SetBattlefieldGroup(Battlefield* bg)
{
    m_bfGroup = bg;
}

void Group::SetGroupMemberFlag(ObjectGuid guid, bool apply, GroupMemberFlags flag)
{
    // Assistants are only available in raid groups
    if (flag == MEMBER_FLAG_ASSISTANT && !isRaidGroup())
        return;

    // Check if player is really in the group
    member_witerator slot = _getMemberWSlot(guid);
    if (slot == m_memberSlots.end())
        return;

    // A member can hold at most one of Main Tank or Main Assist
    switch (flag)
    {
        case MEMBER_FLAG_MAINASSIST:
            if (apply)
                ToggleGroupMemberFlag(slot, MEMBER_FLAG_MAINTANK, false);

            break;
        case MEMBER_FLAG_MAINTANK:
            if (apply)
                ToggleGroupMemberFlag(slot, MEMBER_FLAG_MAINASSIST, false);

            break;
        case MEMBER_FLAG_ASSISTANT:
            break;
        default:
            return;                                                      // This should never happen
    }

    // Switch the actual flag
    ToggleGroupMemberFlag(slot, flag, apply);

    // Preserve the new setting in the db
    if (!isBGGroup() && !isBFGroup())
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_GROUP_MEMBER_FLAG);

        stmt->SetData(0, slot->flags);
        stmt->SetData(1, guid.GetCounter());

        CharacterDatabase.Execute(stmt);
    }

    // Broadcast the changes to the group
    SendUpdate();
}

Difficulty Group::GetDifficulty(bool isRaid) const
{
    return isRaid ? m_raidDifficulty : m_dungeonDifficulty;
}

Difficulty Group::GetDungeonDifficulty() const
{
    return m_dungeonDifficulty;
}

Difficulty Group::GetRaidDifficulty() const
{
    return m_raidDifficulty;
}

bool Group::isRollLootActive() const
{
    return !RollId.empty();
}

Group::Rolls::iterator Group::GetRoll(ObjectGuid Guid, ObjectGuid playerGUID, Optional<uint32> itemSlot)
{
    return std::ranges::find_if(RollId, [&](Roll const* roll)
    {
        if (!roll->isValid())
            return false;

        if (roll->itemGUID == Guid)
            return true;

        if (roll->lootedGUID != Guid)
            return false;

        return itemSlot ? roll->GetSlotFor(playerGUID) == *itemSlot : roll->IsVotePending(playerGUID);
    });
}

void Group::LinkMember(GroupReference* pRef)
{
    m_memberMgr.insertFirst(pRef);
}

void Group::_initRaidSubGroupsCounter()
{
    // Sub group counters initialization
    if (!m_subGroupsCounts)
        m_subGroupsCounts = new uint8[MAX_RAID_SUBGROUPS];

    memset((void*)m_subGroupsCounts, 0, (MAX_RAID_SUBGROUPS)*sizeof(uint8));

    for (member_citerator itr = m_memberSlots.begin(); itr != m_memberSlots.end(); ++itr)
        ++m_subGroupsCounts[itr->group];
}

Group::member_citerator Group::_getMemberCSlot(ObjectGuid Guid) const
{
    for (member_citerator itr = m_memberSlots.begin(); itr != m_memberSlots.end(); ++itr)
        if (itr->guid == Guid)
            return itr;
    return m_memberSlots.end();
}

Group::member_witerator Group::_getMemberWSlot(ObjectGuid Guid)
{
    for (member_witerator itr = m_memberSlots.begin(); itr != m_memberSlots.end(); ++itr)
        if (itr->guid == Guid)
            return itr;
    return m_memberSlots.end();
}

void Group::SubGroupCounterIncrease(uint8 subgroup)
{
    if (m_subGroupsCounts)
        ++m_subGroupsCounts[subgroup];
}

void Group::SubGroupCounterDecrease(uint8 subgroup)
{
    if (m_subGroupsCounts)
        --m_subGroupsCounts[subgroup];
}

void Group::RemoveUniqueGroupMemberFlag(GroupMemberFlags flag)
{
    CharacterDatabaseTransaction trans;
    bool const persist = !isBGGroup() && !isBFGroup();

    for (member_witerator itr = m_memberSlots.begin(); itr != m_memberSlots.end(); ++itr)
    {
        if (itr->flags & flag)
        {
            itr->flags &= ~flag;
            if (persist)
            {
                if (!trans)
                    trans = CharacterDatabase.BeginTransaction();

                CharacterDatabasePreparedStatement* stmt =
                    CharacterDatabase.GetPreparedStatement(CHAR_UPD_GROUP_MEMBER_FLAG);

                stmt->SetData(0, itr->flags);
                stmt->SetData(1, itr->guid.GetCounter());

                trans->Append(stmt);
            }
        }
    }

    if (trans)
        CharacterDatabase.CommitTransaction(trans);
}

void Group::ToggleGroupMemberFlag(member_witerator slot, uint8 flag, bool apply)
{
    if (apply)
        slot->flags |= flag;
    else
        slot->flags &= ~flag;
}

uint32 Group::GetDifficultyChangePreventionTime() const
{
    return _difficultyChangePreventionTime > GameTime::GetGameTime().count() ? _difficultyChangePreventionTime - GameTime::GetGameTime().count() : 0;
}

void Group::SetDifficultyChangePrevention(DifficultyPreventionChangeType type)
{
    _difficultyChangePreventionTime = GameTime::GetGameTime().count() + MINUTE;
    _difficultyChangePreventionType = type;
}

void Group::DoForAllMembers(std::function<void(Player*)> const& worker)
{
    for (GroupReference* itr = GetFirstMember(); itr != nullptr; itr = itr->next())
    {
        Player* member = itr->GetSource();
        if (!member)
            continue;

        worker(member);
    }
}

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

#include "AddonMgr.h"
#include "ByteBuffer.h"
#include "CryptoHash.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "QueryResult.h"
#include "Timer.h"
#include <algorithm>
#include <list>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <zlib.h>

namespace AddonMgr
{
    // Anonymous namespace ensures file scope of all the stuff inside it, even
    // if you add something more to this namespace somewhere else.
    namespace
    {
        // Map of saved addons (in DB), indexed by addon name.
        std::unordered_map<std::string, SavedAddon> m_knownAddons;
        std::shared_mutex m_knownAddonsMutex;
        bool m_knownAddonsLimitLogged = false;
        BannedAddonList m_bannedAddons;
    }

    void LoadFromDB()
    {
        uint32 oldMSTime = getMSTime();

        {
            std::unique_lock<std::shared_mutex> lock(m_knownAddonsMutex);
            m_knownAddons.clear();
            m_knownAddonsLimitLogged = false;
        }

        QueryResult result = CharacterDatabase.Query("SELECT name, crc FROM addons");
        if (!result)
        {
            LOG_WARN("server.loading", ">> Loaded 0 known addons. DB table `addons` is empty!");
            LOG_INFO("server.loading", " ");
            return;
        }

        uint32 count = 0;

        {
            std::unique_lock<std::shared_mutex> lock(m_knownAddonsMutex);
            m_knownAddons.reserve(static_cast<std::size_t>(std::min<uint64>(result->GetRowCount(), MaxKnownAddons)));

            do
            {
                Field* fields = result->Fetch();

                std::string name = fields[0].Get<std::string>();
                uint32 crc = fields[1].Get<uint32>();

                if (name.empty() || name.size() > MaxAddonNameLength)
                    continue;

                if (m_knownAddons.size() >= MaxKnownAddons)
                {
                    if (!m_knownAddonsLimitLogged)
                    {
                        m_knownAddonsLimitLogged = true;
                        LOG_WARN("server.loading",
                            ">> DB table `addons` exceeds the known addon limit ({}), remaining entries skipped",
                            MaxKnownAddons);
                    }

                    break;
                }

                if (m_knownAddons.try_emplace(name, name, crc).second)
                    ++count;
            } while (result->NextRow());
        }

        LOG_INFO("server.loading", ">> Loaded {} known addons in {} ms", count, GetMSTimeDiffToNow(oldMSTime));
        LOG_INFO("server.loading", " ");

        oldMSTime = getMSTime();
        result = CharacterDatabase.Query("SELECT id, name, version, UNIX_TIMESTAMP(timestamp) FROM banned_addons");

        if (result)
        {
            uint32 count2 = 0;
            uint32 offset = 102;

            do
            {
                Field* fields = result->Fetch();

                uint32 Id = fields[0].Get<uint32>() + offset;
                std::array<uint8, 16> NameMD5 = Acore::Crypto::MD5::GetDigestOf(fields[1].Get<std::string>());
                std::array<uint8, 16> VersionMD5 = Acore::Crypto::MD5::GetDigestOf(fields[2].Get<std::string>());
                uint32 Timestamp = uint32(fields[3].Get<uint64>());

                m_bannedAddons.emplace_back(Id, NameMD5, VersionMD5, Timestamp);

                ++count2;
            } while (result->NextRow());

            LOG_INFO("server.loading", ">> Loaded {} banned addons in {} ms", count2, GetMSTimeDiffToNow(oldMSTime));
            LOG_INFO("server.loading", " ");
        }
    }

    void SaveAddon(AddonInfo const& addon)
    {
        if (addon.Name.empty() || addon.Name.size() > MaxAddonNameLength)
            return;

        {
            std::unique_lock<std::shared_mutex> lock(m_knownAddonsMutex);
            if (m_knownAddons.contains(addon.Name))
                return;

            if (m_knownAddons.size() >= MaxKnownAddons)
            {
                if (!m_knownAddonsLimitLogged)
                {
                    m_knownAddonsLimitLogged = true;
                    LOG_WARN("network",
                        "AddonMgr::SaveAddon: known addon limit ({}) reached, ignoring new addons",
                        MaxKnownAddons);
                }

                return;
            }

            m_knownAddons.try_emplace(addon.Name, addon.Name, addon.CRC);
        }

        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_ADDON);

        stmt->SetData(0, addon.Name);
        stmt->SetData(1, addon.CRC);

        CharacterDatabase.Execute(stmt);
    }

    SavedAddon const* GetAddonInfo(std::string const& name)
    {
        std::shared_lock<std::shared_mutex> lock(m_knownAddonsMutex);
        auto itr = m_knownAddons.find(name);
        if (itr != m_knownAddons.end())
            return &itr->second;

        return nullptr;
    }

    void ClearKnownAddonsForTest()
    {
        std::unique_lock<std::shared_mutex> lock(m_knownAddonsMutex);
        m_knownAddons.clear();
        m_knownAddonsLimitLogged = false;
    }

    bool ParseAddonsInfo(ByteBuffer& data, std::list<AddonInfo>& addons)
    {
        addons.clear();

        if (data.rpos() + 4 > data.size())
        {
            LOG_DEBUG("network", "AddonMgr::ParseAddonsInfo: truncated addon info header");
            return false;
        }

        uint32 size;
        data >> size;

        if (!size)
            return true;

        if (size > MaxAddonsUncompressedSize)
        {
            LOG_DEBUG("network", "AddonMgr::ParseAddonsInfo: addon info too big, size {}", size);
            return false;
        }

        if (data.rpos() >= data.size())
        {
            LOG_DEBUG("network", "AddonMgr::ParseAddonsInfo: missing compressed addon data");
            return false;
        }

        uLongf uSize = size;
        std::size_t pos = data.rpos();

        ByteBuffer addonInfo;
        addonInfo.resize(size);

        if (uncompress(addonInfo.contents(), &uSize, data.contents() + pos, data.size() - pos) != Z_OK)
        {
            LOG_DEBUG("network", "AddonMgr::ParseAddonsInfo: addon packet uncompress error");
            return false;
        }

        data.rfinish();

        if (uSize != size)
        {
            LOG_DEBUG("network", "AddonMgr::ParseAddonsInfo: addon info size mismatch (claimed {}, actual {})",
                size, uSize);
            return false;
        }

        try
        {
            uint32 addonsCount;
            addonInfo >> addonsCount;

            if (addonsCount > MaxAddonsCount)
            {
                LOG_DEBUG("network", "AddonMgr::ParseAddonsInfo: too many addons ({}, max {})",
                    addonsCount, MaxAddonsCount);
                return false;
            }

            for (uint32 i = 0; i < addonsCount; ++i)
            {
                std::string addonName;
                uint8 enabled;
                uint32 crc;
                uint32 unk1;

                // check next addon data format correctness
                if (addonInfo.rpos() + 1 > addonInfo.size())
                {
                    LOG_DEBUG("network", "AddonMgr::ParseAddonsInfo: truncated addon entry at index {}", i);
                    addons.clear();
                    return false;
                }

                addonInfo >> addonName;
                if (addonName.empty() || addonName.size() > MaxAddonNameLength)
                {
                    LOG_DEBUG("network", "AddonMgr::ParseAddonsInfo: invalid addon name length ({}, max {})",
                        addonName.size(), MaxAddonNameLength);
                    addons.clear();
                    return false;
                }

                addonInfo >> enabled >> crc >> unk1;

                LOG_DEBUG("network", "ADDON: Name: {}, Enabled: 0x{:x}, CRC: 0x{:x}, Unknown2: 0x{:x}",
                    addonName, enabled, crc, unk1);

                addons.emplace_back(std::move(addonName), enabled, crc, 2, true);
            }

            uint32 currentTime;
            addonInfo >> currentTime;
            LOG_DEBUG("network", "ADDON: CurrentTime: {}", currentTime);

            if (addonInfo.rpos() != addonInfo.size())
                LOG_DEBUG("network", "packet under-read!");
        }
        catch (ByteBufferException const& e)
        {
            LOG_DEBUG("network", "AddonMgr::ParseAddonsInfo: addon packet read error! {}", e.what());
            addons.clear();
            return false;
        }

        return true;
    }

    void WriteAddonsInfo(ByteBuffer& data, std::list<AddonInfo> const& addons)
    {
        static constexpr uint8 addonPublicKey[256] =
        {
            0xC3, 0x5B, 0x50, 0x84, 0xB9, 0x3E, 0x32, 0x42, 0x8C, 0xD0, 0xC7, 0x48, 0xFA, 0x0E, 0x5D, 0x54,
            0x5A, 0xA3, 0x0E, 0x14, 0xBA, 0x9E, 0x0D, 0xB9, 0x5D, 0x8B, 0xEE, 0xB6, 0x84, 0x93, 0x45, 0x75,
            0xFF, 0x31, 0xFE, 0x2F, 0x64, 0x3F, 0x3D, 0x6D, 0x07, 0xD9, 0x44, 0x9B, 0x40, 0x85, 0x59, 0x34,
            0x4E, 0x10, 0xE1, 0xE7, 0x43, 0x69, 0xEF, 0x7C, 0x16, 0xFC, 0xB4, 0xED, 0x1B, 0x95, 0x28, 0xA8,
            0x23, 0x76, 0x51, 0x31, 0x57, 0x30, 0x2B, 0x79, 0x08, 0x50, 0x10, 0x1C, 0x4A, 0x1A, 0x2C, 0xC8,
            0x8B, 0x8F, 0x05, 0x2D, 0x22, 0x3D, 0xDB, 0x5A, 0x24, 0x7A, 0x0F, 0x13, 0x50, 0x37, 0x8F, 0x5A,
            0xCC, 0x9E, 0x04, 0x44, 0x0E, 0x87, 0x01, 0xD4, 0xA3, 0x15, 0x94, 0x16, 0x34, 0xC6, 0xC2, 0xC3,
            0xFB, 0x49, 0xFE, 0xE1, 0xF9, 0xDA, 0x8C, 0x50, 0x3C, 0xBE, 0x2C, 0xBB, 0x57, 0xED, 0x46, 0xB9,
            0xAD, 0x8B, 0xC6, 0xDF, 0x0E, 0xD6, 0x0F, 0xBE, 0x80, 0xB3, 0x8B, 0x1E, 0x77, 0xCF, 0xAD, 0x22,
            0xCF, 0xB7, 0x4B, 0xCF, 0xFB, 0xF0, 0x6B, 0x11, 0x45, 0x2D, 0x7A, 0x81, 0x18, 0xF2, 0x92, 0x7E,
            0x98, 0x56, 0x5D, 0x5E, 0x69, 0x72, 0x0A, 0x0D, 0x03, 0x0A, 0x85, 0xA2, 0x85, 0x9C, 0xCB, 0xFB,
            0x56, 0x6E, 0x8F, 0x44, 0xBB, 0x8F, 0x02, 0x22, 0x68, 0x63, 0x97, 0xBC, 0x85, 0xBA, 0xA8, 0xF7,
            0xB5, 0x40, 0x68, 0x3C, 0x77, 0x86, 0x6F, 0x4B, 0xD7, 0x88, 0xCA, 0x8A, 0xD7, 0xCE, 0x36, 0xF0,
            0x45, 0x6E, 0xD5, 0x64, 0x79, 0x0F, 0x17, 0xFC, 0x64, 0xDD, 0x10, 0x6F, 0xF3, 0xF5, 0xE0, 0xA6,
            0xC3, 0xFB, 0x1B, 0x8C, 0x29, 0xEF, 0x8E, 0xE5, 0x34, 0xCB, 0xD1, 0x2A, 0xCE, 0x79, 0xC3, 0x9A,
            0x0D, 0x36, 0xEA, 0x01, 0xE0, 0xAA, 0x91, 0x20, 0x54, 0xF0, 0x72, 0xD8, 0x1E, 0xC7, 0x89, 0xD2
        };

        if (addons.size() > MaxAddonsCount)
        {
            LOG_ERROR("network", "AddonMgr::WriteAddonsInfo: addon list size ({}) exceeds limit ({})",
                addons.size(), MaxAddonsCount);
        }

        uint32 count = 0;
        for (auto itr = addons.begin(); itr != addons.end() && count < MaxAddonsCount; ++itr, ++count)
        {
            data << uint8(itr->State);

            uint8 crcpub = itr->UsePublicKeyOrCRC;
            data << uint8(crcpub);
            if (crcpub)
            {
                uint8 usepk = (itr->CRC != STANDARD_ADDON_CRC); // If addon is Standard addon CRC
                data << uint8(usepk);
                if (usepk)                                      // if CRC is wrong, add public key (client need it)
                {
                    LOG_DEBUG("network",
                        "ADDON: CRC (0x{:x}) for addon {} is wrong (does not match expected 0x{:x}), sending pubkey",
                        itr->CRC, itr->Name, STANDARD_ADDON_CRC);
                    data.append(addonPublicKey, sizeof(addonPublicKey));
                }

                data << uint32(0);                              /// @todo: Find out the meaning of this.
            }

            data << uint8(0);                                   // UrlProvided
        }

        BannedAddonList const* bannedAddons = GetBannedAddons();
        data << uint32(bannedAddons->size());
        for (auto const& bannedAddon : *bannedAddons)
        {
            data << uint32(bannedAddon.Id);
            data.append(bannedAddon.NameMD5);
            data.append(bannedAddon.VersionMD5);
            data << uint32(bannedAddon.Timestamp);
            data << uint32(1);  // IsBanned
        }
    }

    BannedAddonList const* GetBannedAddons()
    {
        return &m_bannedAddons;
    }

} // Namespace

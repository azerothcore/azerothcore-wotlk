-- DB update 2026_12_31_22 -> 2026_12_31_23
--
-- The Halls of Reflection instance script tracks the wave trash and the Spiritual Reflections by GUID
-- and respawns them after a wipe. Compatibility mode respawns them in place, so the GUIDs stay valid.
DELETE FROM `spawn_group` WHERE `spawnType` = 0 AND (`spawnId` BETWEEN 1971985 AND 1972018 OR `spawnId` BETWEEN 1972020 AND 1972024);
INSERT INTO `spawn_group` (`groupId`, `spawnType`, `spawnId`) VALUES
(1, 0, 1971985), -- Shadowy Mercenary
(1, 0, 1971986), -- Shadowy Mercenary
(1, 0, 1971987), -- Shadowy Mercenary
(1, 0, 1971988), -- Shadowy Mercenary
(1, 0, 1971989), -- Shadowy Mercenary
(1, 0, 1971990), -- Shadowy Mercenary
(1, 0, 1971991), -- Spectral Footman
(1, 0, 1971992), -- Spectral Footman
(1, 0, 1971993), -- Spectral Footman
(1, 0, 1971994), -- Spectral Footman
(1, 0, 1971995), -- Spectral Footman
(1, 0, 1971996), -- Spectral Footman
(1, 0, 1971997), -- Spectral Footman
(1, 0, 1971998), -- Spectral Footman
(1, 0, 1971999), -- Spectral Footman
(1, 0, 1972000), -- Spectral Footman
(1, 0, 1972001), -- Tortured Rifleman
(1, 0, 1972002), -- Tortured Rifleman
(1, 0, 1972003), -- Tortured Rifleman
(1, 0, 1972004), -- Tortured Rifleman
(1, 0, 1972005), -- Tortured Rifleman
(1, 0, 1972006), -- Tortured Rifleman
(1, 0, 1972007), -- Ghostly Priest
(1, 0, 1972008), -- Ghostly Priest
(1, 0, 1972009), -- Ghostly Priest
(1, 0, 1972010), -- Ghostly Priest
(1, 0, 1972011), -- Ghostly Priest
(1, 0, 1972012), -- Ghostly Priest
(1, 0, 1972013), -- Phantom Mage
(1, 0, 1972014), -- Phantom Mage
(1, 0, 1972015), -- Phantom Mage
(1, 0, 1972016), -- Phantom Mage
(1, 0, 1972017), -- Phantom Mage
(1, 0, 1972018), -- Phantom Mage
(1, 0, 1972020), -- Spiritual Reflection
(1, 0, 1972021), -- Spiritual Reflection
(1, 0, 1972022), -- Spiritual Reflection
(1, 0, 1972023), -- Spiritual Reflection
(1, 0, 1972024); -- Spiritual Reflection

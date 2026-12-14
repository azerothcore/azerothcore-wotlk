-- DB update 2026_12_13_03 -> 2026_12_14_00
--
-- Icecrown Citadel heroic: only the raid leader needs the matching Lich King kill achievement
UPDATE `dungeon_access_requirements` SET `leader_only` = 1 WHERE `dungeon_access_id` IN (104, 105) AND `requirement_type` = 0 AND `requirement_id` IN (4530, 4597);

-- DB update 2026_12_29_09 -> 2026_12_29_10
-- Client mask: bit i set = the client adds no allies of RewardFactionID(i + 1) to the rewards
ALTER TABLE `quest_template` CHANGE `Unknown0` `RewardFactionFlags` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `RewardFactionOverride5`;

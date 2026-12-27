-- Client mask: bit i set = no spillover of the reputation with RewardFactionID(i + 1)
ALTER TABLE `quest_template` CHANGE `Unknown0` `RewardFactionFlags` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `RewardFactionOverride5`;

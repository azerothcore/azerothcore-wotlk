-- Restore on-kill reputation for Dark Rune Warrior in Heroic Halls of Stone
DELETE FROM `creature_onkill_reputation` WHERE `creature_id` = 31377;
INSERT INTO `creature_onkill_reputation` (`creature_id`, `RewOnKillRepFaction1`, `RewOnKillRepFaction2`, `MaxStanding1`, `IsTeamAward1`, `RewOnKillRepValue1`, `MaxStanding2`, `IsTeamAward2`, `RewOnKillRepValue2`, `TeamDependent`) VALUES
(31377, 1037, 1052, 7, 0, 15, 7, 0, 15, 1);

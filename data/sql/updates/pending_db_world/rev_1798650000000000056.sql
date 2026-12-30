-- Portal to Wintergrasp (Dalaran): the faction that controls Wintergrasp always sees it, the other one only during the battle
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 30 AND `SourceGroup` = 1 AND `SourceEntry` = 193772;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(30, 1, 193772, 0, 0, 11, 0, 3802, 0, 0, 0, 0, 0, '', 'Portal to Wintergrasp - visible if the Alliance controls Wintergrasp'),
(30, 1, 193772, 0, 0, 6, 0, 469, 0, 0, 0, 0, 0, '', 'Portal to Wintergrasp - visible for Alliance players'),
(30, 1, 193772, 0, 1, 11, 0, 3802, 1, 0, 0, 0, 0, '', 'Portal to Wintergrasp - visible if the Horde controls Wintergrasp'),
(30, 1, 193772, 0, 1, 6, 0, 67, 0, 0, 0, 0, 0, '', 'Portal to Wintergrasp - visible for Horde players'),
(30, 1, 193772, 0, 2, 11, 0, 3801, 1, 0, 0, 0, 0, '', 'Portal to Wintergrasp - visible for everyone during the battle');

-- Teleport to Lake Wintergrasp: landing camps of the Horde (58632) and the Alliance (58633), where BattlefieldWG::OnPlayerJoinWar puts the attackers
DELETE FROM `spell_target_position` WHERE `ID` IN (58632, 58633);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(58632, 0, 571, 5025.857422, 3674.628906, 362.737122, 4.135169, 0),
(58633, 0, 571, 5101.284, 2186.564, 365.549, 3.812, 0);

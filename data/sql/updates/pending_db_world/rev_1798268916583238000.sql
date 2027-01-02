-- Budd (pet): scripted in C++, SmartAI does not handle the commands of the pet bar
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_budd_pet' WHERE `entry` = 32663;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 32663 AND `source_type` = 0;

DELETE FROM `spell_script_names` WHERE `spell_id` = 47031;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(47031, 'spell_q11984_tag_troll');

-- Budd's Attention Span: not saved, Budd does not return after a relog (SPELL_ATTR0_CU_AURA_CANNOT_BE_SAVED)
DELETE FROM `spell_custom_attr` WHERE `spell_id` = 47014;
INSERT INTO `spell_custom_attr` (`spell_id`, `attributes`) VALUES
(47014, 16777216);

-- He yells this line when he tags a troll, and does not say it at random
DELETE FROM `creature_text` WHERE `CreatureID` = 32663 AND ((`GroupID` = 0 AND `ID` = 2) OR `GroupID` = 1);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(32663, 1, 0, 'You be it now, brudda!', 14, 0, 100, 0, 0, 0, 25668, 0, 'Budd - SAY_BUDD_TAG');

DELETE FROM `creature_text_locale` WHERE `CreatureID` = 32663 AND ((`GroupID` = 0 AND `ID` = 2) OR `GroupID` = 1);
INSERT INTO `creature_text_locale` (`CreatureID`, `GroupID`, `ID`, `Locale`, `Text`) VALUES
(32663, 1, 0, 'koKR', '이제 됐습니다, 형제여!'),
(32663, 1, 0, 'zhCN', '兄弟，来吧！');

-- Out Cold stuns only Drakkari trolls that are not stunned or evading (UNIT_STATE_STUNNED | UNIT_STATE_EVADE), Assemble Cage needs a troll stunned by it
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 47035;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 17 AND `SourceEntry` = 47042;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 47035, 0, 0, 31, 0, 3, 26425, 0, 0, 0, 0, '', 'Spell Out Cold (effect 0) targets Drakkari Warrior'),
(13, 1, 47035, 0, 0, 21, 0, 4194312, 0, 0, 1, 0, 0, '', 'Spell Out Cold (effect 0) does not target a stunned or evading Drakkari Warrior'),
(13, 1, 47035, 0, 1, 31, 0, 3, 26447, 0, 0, 0, 0, '', 'Spell Out Cold (effect 0) targets Drakkari Shaman'),
(13, 1, 47035, 0, 1, 21, 0, 4194312, 0, 0, 1, 0, 0, '', 'Spell Out Cold (effect 0) does not target a stunned or evading Drakkari Shaman'),
(17, 0, 47042, 0, 0, 1, 1, 47035, 0, 0, 0, 0, 0, '', 'Spell Assemble Cage requires a target stunned by Out Cold'),
(17, 0, 47042, 0, 0, 31, 1, 3, 26425, 0, 0, 0, 0, '', 'Spell Assemble Cage can only be cast on Drakkari Warrior'),
(17, 0, 47042, 0, 1, 1, 1, 47035, 0, 0, 0, 0, 0, '', 'Spell Assemble Cage requires a target stunned by Out Cold'),
(17, 0, 47042, 0, 1, 31, 1, 3, 26447, 0, 0, 0, 0, '', 'Spell Assemble Cage can only be cast on Drakkari Shaman');

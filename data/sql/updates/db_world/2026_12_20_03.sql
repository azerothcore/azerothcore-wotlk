-- DB update 2026_12_20_02 -> 2026_12_20_03
-- Isle of Conquest: difficulty 1 vehicles use the SpellDifficulty variant of their first spell
-- Keep Cannon (1): Rocket Blast
UPDATE `creature_template_spell` SET `Spell` = 68170, `VerifiedBuild` = 0 WHERE `CreatureID` = 35429 AND `Index` = 0;
-- Siege Turret (1), Alliance and Horde: Fire Cannon
UPDATE `creature_template_spell` SET `Spell` = 69505, `VerifiedBuild` = 0 WHERE `CreatureID` IN (35436, 36357) AND `Index` = 0;
-- Flame Turret (1), Alliance and Horde: Flame Turret
UPDATE `creature_template_spell` SET `Spell` = 68831, `VerifiedBuild` = 0 WHERE `CreatureID` IN (35417, 36358) AND `Index` = 0;
-- Alliance Gunship Cannon (1): Airship Cannon
UPDATE `creature_template_spell` SET `Spell` = 69495, `VerifiedBuild` = 0 WHERE `CreatureID` = 35410 AND `Index` = 0;

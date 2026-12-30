-- DB update 2026_12_30_05 -> 2026_12_30_06
--
CREATE TABLE IF NOT EXISTS `spell_batching` (
  `SpellId` int NOT NULL COMMENT 'spell id, negative = every rank',
  `Flags` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1 always, 2 never, 4 never on creatures, 8 always on any unit',
  `Comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`SpellId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Spell batching overrides';

-- Spells the batching rules would resolve at once but that land with their batch (8: on any unit, cast by a player,
-- their own pet or a creature; 1: when a player or their own pet casts them on another unit), spells that never wait,
-- and stealth openers that do not wait on creatures. Units a player only controls (vehicles, charmed creatures) never
-- wait.
DELETE FROM `spell_batching` WHERE `SpellId` IN (20184, 20185, 20186, 20187, 20271, 20425, 21183, 31804, 32220, 53407, 53408, 53725, 54158, 54498, 54499, 68055, 28772, 60995, -20253, -30153, -25912, -25914, -66196, -66198, 66216, -66188, -66215, 12292, 12880, 14201, 14202, 14203, 14204, 57514, 57516, 57518, 57519, 57520, 57521, 57522, 29341, 37506, 1833, -9005, -8676);
INSERT INTO `spell_batching` (`SpellId`, `Flags`, `Comment`) VALUES
(20184, 8, 'Judgement of Justice'),
(20185, 8, 'Judgement of Light'),
(20186, 8, 'Judgement of Wisdom'),
(20187, 8, 'Judgement of Righteousness'),
(20271, 8, 'Judgement of Light'),
(20425, 8, 'Judgement of Command'),
(21183, 8, 'Heart of the Crusader'),
(31804, 8, 'Judgement of Vengeance'),
(32220, 8, 'Judgement of Blood'),
(53407, 1, 'Judgement of Justice'),
(53408, 1, 'Judgement of Wisdom'),
(53725, 8, 'Judgement of the Martyr'),
(54158, 8, 'Judgement'),
(54498, 8, 'Heart of the Crusader'),
(54499, 8, 'Heart of the Crusader'),
(68055, 8, 'Judgements of the Just'),
(28772, 8, 'Elemental Vulnerability'),
(60995, 2, 'Demon Charge'),
(-20253, 2, 'Intercept'),
(-30153, 2, 'Intercept'),
(-25912, 1, 'Holy Shock'),
(-25914, 1, 'Holy Shock'),
(-66196, 8, 'Threat of Thassarian: Frost Strike'),
(-66198, 8, 'Threat of Thassarian: Obliterate'),
(66216, 8, 'Threat of Thassarian: Plague Strike'),
(-66188, 8, 'Threat of Thassarian: Death Strike'),
(-66215, 8, 'Threat of Thassarian: Blood Strike'),
(12292, 8, 'Death Wish'),
(12880, 8, 'Enrage'),
(14201, 8, 'Enrage'),
(14202, 8, 'Enrage'),
(14203, 8, 'Enrage'),
(14204, 8, 'Enrage'),
(57514, 8, 'Enrage'),
(57516, 8, 'Enrage'),
(57518, 8, 'Enrage'),
(57519, 8, 'Enrage'),
(57520, 8, 'Enrage'),
(57521, 8, 'Enrage'),
(57522, 8, 'Enrage'),
(29341, 2, 'Shadowburn'),
(37506, 2, 'Scatter Shot (stops Auto Shot)'),
(1833, 4, 'Cheap Shot'),
(-9005, 4, 'Pounce'),
(-8676, 4, 'Ambush');

-- Fingers of Frost: a used charge drops on the next spell batch, so a cast in the same batch still gets it
-- (Frostbolt + Deep Freeze)
UPDATE `spell_proc` SET `AttributesMask` = `AttributesMask` | 0x200 WHERE `SpellId` = 74396;

-- Divine Favor: the same for its charge (Holy Light + Holy Shock); otherwise the entry generated from its spell data
DELETE FROM `spell_proc` WHERE `SpellId` = 20216;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(20216, 0, 10, 0xC0200000, 0x10000, 0, 0x14000, 0x7, 0x2, 0, 0x208, 0, 0, 0, 0, 0);

-- Empowered Imp: the same for its charge (Shadow Bolt + Conflagrate); otherwise the entry generated from its spell data
DELETE FROM `spell_proc` WHERE `SpellId` = 47283;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(47283, 0, 5, 0x3A5, 0x8390C0, 0, 0x11000, 0x7, 0x2, 0, 0x208, 0, 0, 0, 0, 0);

DELETE FROM `command` WHERE `name` = 'reload spell_batching';
INSERT INTO `command` (`name`, `security`, `help`) VALUES
('reload spell_batching', 3, 'Syntax: .reload spell_batching\nReload spell_batching table.');

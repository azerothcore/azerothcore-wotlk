-- The table definitions the tests run against, given to the script with --schema-dir.
-- A small copy of what the value range check needs, so a change to the real tables in
-- data/sql does not break the tests.

CREATE TABLE `creature` (
  `guid` int unsigned NOT NULL AUTO_INCREMENT,
  `id` int unsigned NOT NULL DEFAULT '0',
  `phaseMask` int unsigned NOT NULL DEFAULT '1',
  `spawntimesecs` int unsigned NOT NULL DEFAULT '120',
  `npcflag` int unsigned NOT NULL DEFAULT '0',
  `unit_flags` int unsigned NOT NULL DEFAULT '0',
  `dynamicflags` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE `creature_template_model` (
  `CreatureID` int unsigned NOT NULL,
  `Idx` smallint unsigned NOT NULL DEFAULT '0',
  `CreatureDisplayID` int unsigned NOT NULL,
  `DisplayScale` float NOT NULL DEFAULT '1',
  `Probability` float NOT NULL DEFAULT '0',
  `VerifiedBuild` smallint unsigned DEFAULT NULL,
  PRIMARY KEY (`CreatureID`,`Idx`),
  CONSTRAINT `creature_template_model_chk_1` CHECK ((`Idx` <= 3))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE `creature_template_spell` (
  `CreatureID` int unsigned NOT NULL,
  `Index` tinyint unsigned NOT NULL DEFAULT '0',
  `Spell` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`CreatureID`,`Index`),
  CONSTRAINT `creature_template_spell_chk_1` CHECK (((`Index` >= 0) and (`Index` <= 7)))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE `creature_sparring` (
  `GUID` int unsigned NOT NULL,
  `SparringPCT` float NOT NULL,
  PRIMARY KEY (`GUID`),
  CONSTRAINT `creature_sparring_chk_1` CHECK ((`SparringPCT` between 0 and 100))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE `creature_formations` (
  `leaderGUID` int unsigned NOT NULL DEFAULT '0',
  `memberGUID` int unsigned NOT NULL DEFAULT '0',
  `dist` float NOT NULL DEFAULT '0',
  `angle` float NOT NULL DEFAULT '0',
  PRIMARY KEY (`memberGUID`),
  CONSTRAINT `creature_formations_chk_1` CHECK (((`dist` >= 0) and (`angle` >= 0)))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE `game_event` (
  `eventEntry` tinyint unsigned NOT NULL COMMENT 'Entry of the game event',
  `description` varchar(255) DEFAULT NULL,
  PRIMARY KEY (`eventEntry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- Only for the tests: widened by an ALTER TABLE in a prepared statement, in the update
CREATE TABLE `prep_fixture` (
  `id` int unsigned NOT NULL,
  `val` smallint unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- Only for the tests: the comment text holds a word the type does not have
CREATE TABLE `codestyle_schema_fixture` (
  `id` int unsigned NOT NULL,
  `signed_value` int NOT NULL DEFAULT '0' COMMENT 'not unsigned, whatever this text says',
  `dropped_value` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- Only for the tests: changed, renamed and constrained by the update, in that order
CREATE TABLE `order_fixture` (
  `id` int unsigned NOT NULL,
  `n` int NOT NULL DEFAULT '0',
  `pct` float NOT NULL DEFAULT '0',
  `big` bigint NOT NULL DEFAULT '0',
  PRIMARY KEY (`id`),
  CONSTRAINT `order_fixture_chk_1` CHECK ((`pct` >= 0)),
  CONSTRAINT `order_fixture_chk_2` CHECK ((`big` <= 9007199254740992))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

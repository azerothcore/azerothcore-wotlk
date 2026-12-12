--
-- Add `game_event_locale` for localized game-event descriptions.
-- Mirrors the other *_locale tables. Read by GameEventMgr::LoadEventLocales(); the event-start
-- announcement (LANG_EVENTMESSAGE) is then sent to each player in their own client locale.
-- enUS uses the base `game_event`.`description` (no row required here).
--
CREATE TABLE IF NOT EXISTS `game_event_locale` (
    `eventEntry` tinyint unsigned NOT NULL DEFAULT '0',
    `locale` varchar(4) NOT NULL,
    `description` text,
    PRIMARY KEY (`eventEntry`, `locale`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

--
-- Seed deDE game-event descriptions for every announced, holiday-linked event.
-- Each of these game_events has a Holidays.dbc entry; the German strings are the matching
-- HolidayNames.dbc names, extracted from a 3.3.5a client (locale deDE). Covers the festivals
-- plus the Call to Arms battleground weekends, the fishing contests, and the Darkmoon Faire /
-- Brewfest setup phases.
-- HolidayNames.dbc has no location or setup phase, so the Darkmoon Faire and Brewfest Building
-- rows mirror the enUS description instead: the zone from AreaTable.dbc (deDE) in parentheses,
-- and an "Aufbau: " prefix for the setup events.
-- Only deDE is seeded: a WotLK client's DBCs carry strings for that client's own locale only,
-- so other locales must be extracted from a client of that locale. enUS uses the base
-- `game_event`.`description` and needs no row here.
--
DELETE FROM `game_event_locale` WHERE `eventEntry` IN (1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 15, 18, 19, 20, 21, 23, 24, 26, 50, 51, 53, 54, 64, 70, 71, 72, 77, 91) AND `locale` = 'deDE';
INSERT INTO `game_event_locale` (`eventEntry`, `locale`, `description`) VALUES
(1, 'deDE', 'Sonnenwendfest'),
(2, 'deDE', 'Winterhauchfest'),
(3, 'deDE', 'Dunkelmond-Jahrmarkt (Wälder von Terokkar)'),
(4, 'deDE', 'Dunkelmond-Jahrmarkt (Wald von Elwynn)'),
(5, 'deDE', 'Dunkelmond-Jahrmarkt (Mulgore)'),
(7, 'deDE', 'Mondfest'),
(8, 'deDE', 'Liebe liegt in der Luft'),
(9, 'deDE', 'Nobelgartenfest'),
(10, 'deDE', 'Kinderwoche'),
(11, 'deDE', 'Erntedankfest'),
(12, 'deDE', 'Schlotternächte'),
(15, 'deDE', 'Anglerwettbewerb im Schlingendorntal'),
(18, 'deDE', 'Zu den Waffen: Alteractal'),
(19, 'deDE', 'Zu den Waffen: Kriegshymnenschlucht'),
(20, 'deDE', 'Zu den Waffen: Arathibecken'),
(21, 'deDE', 'Zu den Waffen: Auge des Sturms'),
(23, 'deDE', 'Aufbau: Dunkelmond-Jahrmarkt (Wald von Elwynn)'),
(24, 'deDE', 'Braufest'),
(26, 'deDE', 'Pilgerfreudenfest'),
(50, 'deDE', 'Piratentag'),
(51, 'deDE', 'Tag der Toten'),
(53, 'deDE', 'Zu den Waffen: Strand der Uralten'),
(54, 'deDE', 'Zu den Waffen: Insel der Eroberung'),
(64, 'deDE', 'Angelwettstreit der Kalu''ak'),
(70, 'deDE', 'Aufbau: Braufest (Eisenschmiede)'),
(71, 'deDE', 'Aufbau: Dunkelmond-Jahrmarkt (Mulgore)'),
(72, 'deDE', 'Feuerwerksspektakel'),
(77, 'deDE', 'Aufbau: Dunkelmond-Jahrmarkt (Wälder von Terokkar)'),
(91, 'deDE', 'Aufbau: Braufest (Orgrimmar)');

-- DB update 2026_12_10_00 -> 2026_12_10_01
--
DELETE FROM `acore_string` WHERE `entry` IN (35503, 35504);
INSERT INTO `acore_string` (`entry`, `content_default`) VALUES
(35503, 'Nobody'),
(35504, 'Unknown');

DELETE FROM `acore_string_locale` WHERE `entry` IN (35503, 35504);
INSERT INTO `acore_string_locale` (`entry`, `locale`, `content`) VALUES
(35503, 'koKR', '없음'),
(35503, 'frFR', 'Personne'),
(35503, 'deDE', 'Niemand'),
(35503, 'zhCN', '无'),
(35503, 'zhTW', '無'),
(35503, 'esES', 'Nadie'),
(35503, 'esMX', 'Nadie'),
(35503, 'ruRU', 'Никто'),
(35504, 'koKR', '알 수 없음'),
(35504, 'frFR', 'Inconnu'),
(35504, 'deDE', 'Unbekannt'),
(35504, 'zhCN', '未知'),
(35504, 'zhTW', '未知'),
(35504, 'esES', 'Desconocido'),
(35504, 'esMX', 'Desconocido'),
(35504, 'ruRU', 'Неизвестно');

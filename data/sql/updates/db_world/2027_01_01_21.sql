-- DB update 2027_01_01_20 -> 2027_01_01_21
-- acore_string_locale texts auto-translated by Claude Opus 5.6 (Anthropic)
DELETE FROM `acore_string` WHERE `entry` = 2026;
INSERT INTO `acore_string` (`entry`, `content_default`) VALUES
(2026, 'Showing list of escalated tickets.');

DELETE FROM `acore_string_locale` WHERE `entry` = 2026 AND `locale` IN ('koKR', 'frFR', 'deDE', 'zhCN', 'zhTW', 'esES', 'esMX', 'ruRU');
INSERT INTO `acore_string_locale` (`entry`, `locale`, `content`) VALUES
(2026, 'koKR', '상급자에게 이관된 문의 목록을 표시합니다.'),
(2026, 'frFR', 'Affichage de la liste des tickets transmis à un niveau supérieur.'),
(2026, 'deDE', 'Zeige die Liste der eskalierten Tickets an.'),
(2026, 'zhCN', '显示已上报的工单列表。'),
(2026, 'zhTW', '顯示已上報的工單列表。'),
(2026, 'esES', 'Mostrando la lista de tickets escalados.'),
(2026, 'esMX', 'Mostrando la lista de tickets escalados.'),
(2026, 'ruRU', 'Список запросов, переданных на более высокий уровень.');

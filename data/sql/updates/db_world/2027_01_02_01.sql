-- DB update 2027_01_02_00 -> 2027_01_02_01
-- Game event lines of .npc info and .gobject info
-- acore_string_locale texts auto-translated by Claude Opus 5.6 (Anthropic)
DELETE FROM `acore_string` WHERE `entry` IN (35506, 35507, 35508);
INSERT INTO `acore_string` (`entry`, `content_default`) VALUES
(35506, 'Spawned while game event runs: {}'),
(35507, 'Removed while game event runs: {}'),
(35508, ' (spawns: {})');

DELETE FROM `acore_string_locale` WHERE `entry` IN (35506, 35507, 35508) AND `locale` IN ('koKR', 'frFR', 'deDE', 'zhCN', 'zhTW', 'esES', 'esMX', 'ruRU');
INSERT INTO `acore_string_locale` (`entry`, `locale`, `content`) VALUES
(35506, 'koKR', '게임 이벤트 진행 중 생성됨: {}'),
(35506, 'frFR', 'Présent pendant l''événement : {}'),
(35506, 'deDE', 'Erscheint während des Spielereignisses: {}'),
(35506, 'zhCN', '游戏事件进行期间刷新：{}'),
(35506, 'zhTW', '遊戲事件進行期間重生：{}'),
(35506, 'esES', 'Aparece durante el evento: {}'),
(35506, 'esMX', 'Aparece durante el evento: {}'),
(35506, 'ruRU', 'Появляется во время игрового события: {}'),
(35507, 'koKR', '게임 이벤트 진행 중 제거됨: {}'),
(35507, 'frFR', 'Retiré pendant l''événement : {}'),
(35507, 'deDE', 'Entfernt während des Spielereignisses: {}'),
(35507, 'zhCN', '游戏事件进行期间移除：{}'),
(35507, 'zhTW', '遊戲事件進行期間移除：{}'),
(35507, 'esES', 'Se retira durante el evento: {}'),
(35507, 'esMX', 'Se retira durante el evento: {}'),
(35507, 'ruRU', 'Убирается во время игрового события: {}'),
(35508, 'koKR', ' (생성 지점: {})'),
(35508, 'frFR', ' (points d''apparition : {})'),
(35508, 'deDE', ' (Spawns: {})'),
(35508, 'zhCN', '（刷新点：{}）'),
(35508, 'zhTW', '（重生點：{}）'),
(35508, 'esES', ' (apariciones: {})'),
(35508, 'esMX', ' (apariciones: {})'),
(35508, 'ruRU', ' (точек появления: {})');

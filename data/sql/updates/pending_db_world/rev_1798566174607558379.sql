-- Texts for .settings announcer <type> without on or off
DELETE FROM `acore_string` WHERE `entry` IN (5147, 5148);
INSERT INTO `acore_string` (`entry`, `content_default`) VALUES
(5147, 'Your setting for global {} messages: on.'),
(5148, 'Your setting for global {} messages: off.');

DELETE FROM `acore_string_locale` WHERE `entry` IN (5147, 5148);
INSERT INTO `acore_string_locale` (`entry`, `locale`, `content`) VALUES
(5147, 'koKR', '전역 {} 메시지 설정: 켜짐.'),
(5147, 'frFR', 'Votre réglage pour les messages globaux {} : activé.'),
(5147, 'deDE', 'Eure Einstellung für globale {}-Nachrichten: an.'),
(5147, 'zhCN', '你的全局 {} 消息设置：开启。'),
(5147, 'zhTW', '你的全域 {} 訊息設定：開啟。'),
(5147, 'esES', 'Tu ajuste para los mensajes globales {}: activado.'),
(5147, 'esMX', 'Tu ajuste para los mensajes globales {}: activado.'),
(5147, 'ruRU', 'Ваша настройка глобальных сообщений ({}): включено.'),
(5148, 'koKR', '전역 {} 메시지 설정: 꺼짐.'),
(5148, 'frFR', 'Votre réglage pour les messages globaux {} : désactivé.'),
(5148, 'deDE', 'Eure Einstellung für globale {}-Nachrichten: aus.'),
(5148, 'zhCN', '你的全局 {} 消息设置：关闭。'),
(5148, 'zhTW', '你的全域 {} 訊息設定：關閉。'),
(5148, 'esES', 'Tu ajuste para los mensajes globales {}: desactivado.'),
(5148, 'esMX', 'Tu ajuste para los mensajes globales {}: desactivado.'),
(5148, 'ruRU', 'Ваша настройка глобальных сообщений ({}): выключено.');

UPDATE `command` SET `help` = 'Syntax: .settings announcer <type> [on/off].\nEnables or disables receiving announcements. Without on or off, shows your current setting. Valid announcement types are: \'autobroadcast\', \'arena\', \'bg\', \'pvpstart\' and \'pvpall\'' WHERE `name` = 'settings announcer';

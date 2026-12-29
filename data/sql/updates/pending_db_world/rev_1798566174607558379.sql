-- Texts for .settings announcer <type> without on or off
DELETE FROM `acore_string` WHERE `entry` IN (5147, 5148);
INSERT INTO `acore_string` (`entry`, `content_default`) VALUES
(5147, 'You are currently receiving global {} messages.'),
(5148, 'You are currently not receiving global {} messages.');

DELETE FROM `acore_string_locale` WHERE `entry` IN (5147, 5148);
INSERT INTO `acore_string_locale` (`entry`, `locale`, `content`) VALUES
(5147, 'koKR', '현재 전역 {} 메시지를 받고 있습니다.'),
(5147, 'frFR', 'Vous recevez actuellement les messages globaux {}.'),
(5147, 'deDE', 'Ihr erhaltet derzeit globale {}-Nachrichten.'),
(5147, 'zhCN', '你目前会收到全局 {} 消息。'),
(5147, 'zhTW', '你目前會收到全域 {} 訊息。'),
(5147, 'esES', 'Actualmente recibes mensajes globales {}.'),
(5147, 'esMX', 'Actualmente recibes mensajes globales {}.'),
(5147, 'ruRU', 'Сейчас вы получаете глобальные сообщения: {}.'),
(5148, 'koKR', '현재 전역 {} 메시지를 받지 않고 있습니다.'),
(5148, 'frFR', 'Vous ne recevez actuellement pas les messages globaux {}.'),
(5148, 'deDE', 'Ihr erhaltet derzeit keine globalen {}-Nachrichten.'),
(5148, 'zhCN', '你目前不会收到全局 {} 消息。'),
(5148, 'zhTW', '你目前不會收到全域 {} 訊息。'),
(5148, 'esES', 'Actualmente no recibes mensajes globales {}.'),
(5148, 'esMX', 'Actualmente no recibes mensajes globales {}.'),
(5148, 'ruRU', 'Сейчас вы не получаете глобальные сообщения: {}.');

UPDATE `command` SET `help` = 'Syntax: .settings announcer <type> [on/off].\nDisables receiving announcements. Without on or off, shows the current setting. Valid announcement types are: \'autobroadcast\', \'arena\', \'bg\', \'pvpstart\' and \'pvpall\'' WHERE `name` = 'settings announcer';

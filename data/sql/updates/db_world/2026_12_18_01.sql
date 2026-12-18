-- DB update 2026_12_18_00 -> 2026_12_18_01
-- acore_string_locale texts auto-translated by Claude Opus 5.5 (Anthropic)
DELETE FROM `acore_string` WHERE `entry` = 35505;
INSERT INTO `acore_string` (`entry`, `content_default`) VALUES
(35505, 'You tried to use [{}], but this server has AllowTwoSide.Interaction.RacialLanguages disabled, so your message was sent in a language everyone understands.');

DELETE FROM `acore_string_locale` WHERE `entry` = 35505;
INSERT INTO `acore_string_locale` (`entry`, `locale`, `content`) VALUES
(35505, 'koKR', '[{}]을(를) 사용하려고 했지만, 이 서버는 AllowTwoSide.Interaction.RacialLanguages가 비활성화되어 있어 메시지가 모두가 이해할 수 있는 언어로 전송되었습니다.'),
(35505, 'frFR', 'Vous avez essayé d''utiliser [{}], mais ce serveur a désactivé AllowTwoSide.Interaction.RacialLanguages : votre message a été envoyé dans une langue comprise par tous.'),
(35505, 'deDE', 'Ihr habt versucht, [{}] zu verwenden, aber auf diesem Server ist AllowTwoSide.Interaction.RacialLanguages deaktiviert. Eure Nachricht wurde in einer Sprache gesendet, die alle verstehen.'),
(35505, 'zhCN', '你试图使用[{}]，但此服务器已禁用 AllowTwoSide.Interaction.RacialLanguages，你的消息已以所有人都能理解的语言发送。'),
(35505, 'zhTW', '你試圖使用[{}]，但此伺服器已停用 AllowTwoSide.Interaction.RacialLanguages，你的訊息已以所有人都能理解的語言傳送。'),
(35505, 'esES', 'Has intentado usar [{}], pero este servidor tiene desactivado AllowTwoSide.Interaction.RacialLanguages, así que tu mensaje se ha enviado en un idioma que todos entienden.'),
(35505, 'esMX', 'Intentaste usar [{}], pero este servidor tiene desactivado AllowTwoSide.Interaction.RacialLanguages, así que tu mensaje se envió en un idioma que todos entienden.'),
(35505, 'ruRU', 'Вы попытались использовать [{}], но на этом сервере отключён параметр AllowTwoSide.Interaction.RacialLanguages, поэтому ваше сообщение отправлено на языке, понятном всем.');

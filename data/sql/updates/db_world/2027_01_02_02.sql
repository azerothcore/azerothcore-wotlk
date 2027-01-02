-- DB update 2027_01_02_01 -> 2027_01_02_02
--
DELETE FROM `command` WHERE `name` = 'go gameobject name';
INSERT INTO `command` (`name`, `security`, `help`) VALUES
('go gameobject name', 1, 'Syntax: .go gameobject name $gameobject_template.name\r\nTeleports you to a gameobject using the `name` value of `gameobject_template` table.\r\nIf several gameobjects with that name are spawned, you are teleported to the one with the lowest `guid`.\r\nDo not put quotes around names with spaces, example: .go gameobject name Shallow Grave');

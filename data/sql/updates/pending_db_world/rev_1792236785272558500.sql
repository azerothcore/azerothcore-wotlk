ALTER TABLE `gameobject_addon` ADD COLUMN `scale` FLOAT NOT NULL DEFAULT 0 AFTER `invisibilityValue`;

DELETE FROM `command` WHERE `name` = 'gobject set scale';
INSERT INTO `command` (`name`, `security`, `help`) VALUES
('gobject set scale', 2, 'Syntax: .gobject set scale #guid #scale\nSets the scale (0.1 to 10) of the gameobject spawn #guid, stores it in `gameobject_addon` and respawns the object at its new size. Pooled and transport objects take the new size on their next spawn.');

DELETE FROM `acore_string` WHERE `entry` IN (35503, 35504);
INSERT INTO `acore_string` (`entry`, `content_default`) VALUES
(35503, 'Game Object |cffffffff|Hgameobject:{}|h[{}]|h|r (GUID: {}) scaled to {}'),
(35504, 'Game Object (GUID: {}) scale set to {}. It belongs to a pool or a transport, so the new size shows the next time it spawns.');

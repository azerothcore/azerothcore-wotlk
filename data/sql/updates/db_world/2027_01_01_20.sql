-- DB update 2027_01_01_19 -> 2027_01_01_20
-- Correct German and Simplified Chinese command and announcement text by entry and locale.
-- 161 zhCN: Remove-bit output has a split percent marker and loses the field index.
UPDATE `acore_string_locale`
SET `content` = '已清除位 {}，所在字段：{}。'
WHERE `entry` = 161 AND `locale` = 'zhCN';
-- 162 zhCN: Set-bit output has a split percent marker and loses the field index.
UPDATE `acore_string_locale`
SET `content` = '已设置位 {}，所在字段：{}。'
WHERE `entry` = 162 AND `locale` = 'zhCN';
-- 175 zhCN: Liquid status uses full-width printf tokens instead of the five supplied values.
UPDATE `acore_string_locale`
SET `content` = '液面高度：{}，地面高度：{}，类型：{}，标志：{}，状态：{}。'
WHERE `entry` = 175 AND `locale` = 'zhCN';
-- 201 deDE: GUID output prints a literal %X after the single formatted GUID.
UPDATE `acore_string_locale`
SET `content` = 'Objekt-GUID: {}'
WHERE `entry` = 201 AND `locale` = 'deDE';
-- 201 zhCN: GUID output prints a literal %X after the single formatted GUID.
UPDATE `acore_string_locale`
SET `content` = '对象 GUID：{}'
WHERE `entry` = 201 AND `locale` = 'zhCN';
-- 349 zhCN: The title chat link contains printf remnants and no usable fmt slots.
UPDATE `acore_string_locale`
SET `content` = '{}（索引：{}）- |cffffffff|Htitle:{}|h[{} {}]|h|r {} {} '
WHERE `entry` = 349 AND `locale` = 'zhCN';
-- 350 zhCN: Title console output contains printf remnants instead of six fields.
UPDATE `acore_string_locale`
SET `content` = '{}（索引：{}）- [{} {}] {} {} '
WHERE `entry` = 350 AND `locale` = 'zhCN';
-- 468 zhCN: Aura detail output contains literal % s and % u fragments and loses four slots.
UPDATE `acore_string_locale`
SET `content` = 'ID：{} {} 效果掩码：{} 剩余次数：{} 叠加层数：{} 栏位：{} 持续时间：{} 最大持续时间：{} {} {} 施法者：{} GUID：{}'
WHERE `entry` = 468 AND `locale` = 'zhCN';
-- 469 zhCN: Aura type label has a split percent marker and loses the type argument.
UPDATE `acore_string_locale`
SET `content` = '目标单位有 {} 个光环，类型为 {}：'
WHERE `entry` = 469 AND `locale` = 'zhCN';
-- 515 zhCN: An extra leading slot shifts the creature link ID to the name. The link type is also corrupted.
UPDATE `acore_string_locale`
SET `content` = '{} -（条目：{}）|cffffffff|Hcreature:{}|h[{} X:{} Y:{} Z:{} MapId:{}]|h|r'
WHERE `entry` = 515 AND `locale` = 'zhCN';
-- 555 deDE: NPC SetData feedback says hovering was enabled and omits all six fields.
UPDATE `acore_string_locale`
SET `content` = 'SetData ausgeführt für [GUID: {}, Eintrag: {}, Name: {}] Feld: {}, Daten: {}, mit {}'
WHERE `entry` = 555 AND `locale` = 'deDE';
-- 555 zhCN: NPC SetData feedback says hovering was enabled and omits all six fields.
UPDATE `acore_string_locale`
SET `content` = '已对 [GUID：{}，条目：{}，名称：{}] 执行 SetData，字段：{}，数据：{}，使用 {}'
WHERE `entry` = 555 AND `locale` = 'zhCN';
-- 556 deDE: Nearby creature summary says hovering was disabled instead of showing distance and count.
UPDATE `acore_string_locale`
SET `content` = 'Kreaturen in der Nähe (Distanz {}): {} '
WHERE `entry` = 556 AND `locale` = 'deDE';
-- 562 zhCN: Debug update uses full-width printf remnants instead of GUID, index and value.
UPDATE `acore_string_locale`
SET `content` = 'GUID={} 的更新索引：{}，值：{}。'
WHERE `entry` = 562 AND `locale` = 'zhCN';
-- 566 zhCN: Unsigned field output has a split percent marker and drops the value.
UPDATE `acore_string_locale`
SET `content` = '已将 {} 的字段 {} 设为 uint32 值 {}。'
WHERE `entry` = 566 AND `locale` = 'zhCN';
-- 712 deDE: Queue announcement needs seven arguments but receives five. fmt throws argument not found.
UPDATE `acore_string_locale`
SET `content` = '|cffff0000[Schlachtfeld-Warteschlange]:|r {} -- [{}-{}] [{}/{}]|r'
WHERE `entry` = 712 AND `locale` = 'deDE';
-- 712 zhCN: Queue announcement needs seven arguments but receives five. fmt throws argument not found.
UPDATE `acore_string_locale`
SET `content` = '|cffff0000[战场排队公告]:|r {} -- [{}-{}] [{}/{}]|r'
WHERE `entry` = 712 AND `locale` = 'zhCN';
-- 854 deDE: The total mail count prints as literal %I64u.
UPDATE `acore_string_locale`
SET `content` = '| Post: {} gelesen/{} insgesamt'
WHERE `entry` = 854 AND `locale` = 'deDE';
-- 878 zhCN: The account email prints as a literal full-width percent-s token.
UPDATE `acore_string_locale`
SET `content` = '您的电子邮箱是：{}'
WHERE `entry` = 878 AND `locale` = 'zhCN';
-- 1128 zhCN: Taxi node chat link contains a literal % s fragment and shifts coordinates.
UPDATE `acore_string_locale`
SET `content` = '{} - |cffffffff|Htaxinode:{}|h[{} {}]|h|r（地图：{} X:{} Y:{} Z:{}）'
WHERE `entry` = 1128 AND `locale` = 'zhCN';
-- 1129 zhCN: Taxi node console output contains a literal % s fragment and shifts coordinates.
UPDATE `acore_string_locale`
SET `content` = '{} - {} {}（地图：{} X:{} Y:{} Z:{}）'
WHERE `entry` = 1129 AND `locale` = 'zhCN';
-- 1139 zhCN: Player follow output contains obsolete percent tokens instead of name and GUID.
UPDATE `acore_string_locale`
SET `content` = '   跟随玩家 {}（GUID：{}）'
WHERE `entry` = 1139 AND `locale` = 'zhCN';
-- 1140 zhCN: Creature follow output contains obsolete percent tokens instead of name and GUID.
UPDATE `acore_string_locale`
SET `content` = '   跟随生物 {}（GUID：{}）'
WHERE `entry` = 1140 AND `locale` = 'zhCN';
-- 1143 zhCN: Movement flags use full-width printf tokens instead of two flag values.
UPDATE `acore_string_locale`
SET `content` = '目标的移动标志：{}，额外移动标志：{}。'
WHERE `entry` = 1143 AND `locale` = 'zhCN';
-- 1144 zhCN: Updated movement flags use full-width printf tokens instead of two flag values.
UPDATE `acore_string_locale`
SET `content` = '目标的移动标志已设为 {}，额外移动标志已设为 {}。'
WHERE `entry` = 1144 AND `locale` = 'zhCN';
-- 2014 zhCN: Unassign error prints a full-width percent-d token instead of the ticket ID.
UPDATE `acore_string_locale`
SET `content` = '工单 {} 尚未分配，无法取消分配。'
WHERE `entry` = 2014 AND `locale` = 'zhCN';
-- 5017 deDE: Map lookup appends the raid label directly, leaving the obsolete reset timer slot visible.
UPDATE `acore_string_locale`
SET `content` = '[Schlachtzug]'
WHERE `entry` = 5017 AND `locale` = 'deDE';
-- 6613 deDE: GM announcement needs two arguments but receives only the message. fmt throws argument not found.
UPDATE `acore_string_locale`
SET `content` = '|cfff00000[GM-Ankündigung]: {}|r'
WHERE `entry` = 6613 AND `locale` = 'deDE';
-- 30000 zhCN: First-login chat restriction says ready instead of explaining the required play time.
UPDATE `acore_string_locale`
SET `content` = '游戏时间达到 {} 分钟后才能发言。您可以使用队伍和公会聊天。'
WHERE `entry` = 30000 AND `locale` = 'zhCN';

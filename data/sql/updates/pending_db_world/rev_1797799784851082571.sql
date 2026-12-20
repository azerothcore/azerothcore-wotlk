-- Correct localized command and announcement text only where the previously reviewed value is still present.
-- 161 zhCN: Remove-bit output has a split percent marker and loses the field index.
UPDATE `acore_string_locale`
SET `content` = '已清除位 {}，所在字段：{}。'
WHERE `entry` = 161 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '70175b1629130e027ab685f0cc9ee027455eba21aa4828f1136329a38c50977d';
-- 162 zhCN: Set-bit output has a split percent marker and loses the field index.
UPDATE `acore_string_locale`
SET `content` = '已设置位 {}，所在字段：{}。'
WHERE `entry` = 162 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '9e8e45e8d9c77f8f7c7173710cdc704ef14b8521e0e5942d23fc3d2c63c1b1ce';
-- 175 zhCN: Liquid status uses full-width printf tokens instead of the five supplied values.
UPDATE `acore_string_locale`
SET `content` = '液面高度：{}，地面高度：{}，类型：{}，标志：{}，状态：{}。'
WHERE `entry` = 175 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '010d3e79dc64550c53e1ae1ee6578bef21417d17763ba65aad2e523c03ff8eee';
-- 201 deDE: GUID output prints a literal %X after the single formatted GUID.
UPDATE `acore_string_locale`
SET `content` = 'Objekt-GUID: {}'
WHERE `entry` = 201 AND `locale` = 'deDE'
  AND SHA2(`content`, 256) = '339e5584cf44e16a07706e984704e95cafb352b88af725af0582aab74f430d06';
-- 201 zhCN: GUID output prints a literal %X after the single formatted GUID.
UPDATE `acore_string_locale`
SET `content` = '对象 GUID：{}'
WHERE `entry` = 201 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '2698fe8c0daef2b0750ed29171bf69e6e069505aad533b57fa09da3e8be34d8c';
-- 349 zhCN: The title chat link contains printf remnants and no usable fmt slots.
UPDATE `acore_string_locale`
SET `content` = '{}（索引：{}）- |cffffffff|Htitle:{}|h[{} {}]|h|r {} {} '
WHERE `entry` = 349 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '585d2ae4564d6031a307bb202c166a7a18fe1b4958363b9212b6cb1f77b308ca';
-- 350 zhCN: Title console output contains printf remnants instead of six fields.
UPDATE `acore_string_locale`
SET `content` = '{}（索引：{}）- [{} {}] {} {} '
WHERE `entry` = 350 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = 'da30801a5aadcb782af689147c2f1cf6be311b8bc0d7297887a66a683c947c50';
-- 468 zhCN: Aura detail output contains literal % s and % u fragments and loses four slots.
UPDATE `acore_string_locale`
SET `content` = 'ID：{} {} 效果掩码：{} 剩余次数：{} 叠加层数：{} 栏位：{} 持续时间：{} 最大持续时间：{} {} {} 施法者：{} GUID：{}'
WHERE `entry` = 468 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = 'f08210726402af041e43670a403c56ee957a639944421c0c0d186b55aa18f61b';
-- 469 zhCN: Aura type label has a split percent marker and loses the type argument.
UPDATE `acore_string_locale`
SET `content` = '目标单位有 {} 个光环，类型为 {}：'
WHERE `entry` = 469 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '969314e4cde85f8f885e2c6627a80b8f1d1dfa0ac4abb6abbd7900065351dab6';
-- 515 zhCN: An extra leading slot shifts the creature link ID to the name. The link type is also corrupted.
UPDATE `acore_string_locale`
SET `content` = '{} -（条目：{}）|cffffffff|Hcreature:{}|h[{} X:{} Y:{} Z:{} MapId:{}]|h|r'
WHERE `entry` = 515 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = 'a0cbfcca47463b53c3e3c7685923dd7650abf254e2efba6de960f9f23b6aa283';
-- 555 deDE: NPC SetData feedback says hovering was enabled and omits all six fields.
UPDATE `acore_string_locale`
SET `content` = 'SetData ausgeführt für [GUID: {}, Eintrag: {}, Name: {}] Feld: {}, Daten: {}, mit {}'
WHERE `entry` = 555 AND `locale` = 'deDE'
  AND SHA2(`content`, 256) = 'ad932955c0832a1b0486d8d4103210ba2c69acc6ed9918ed0d1f5c6df743c3f9';
-- 555 zhCN: NPC SetData feedback says hovering was enabled and omits all six fields.
UPDATE `acore_string_locale`
SET `content` = '已对 [GUID：{}，条目：{}，名称：{}] 执行 SetData，字段：{}，数据：{}，使用 {}'
WHERE `entry` = 555 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '099969863d999e30fba1ab0b3b22a9801244614f3ca639b2adfc482a4b189a21';
-- 556 deDE: Nearby creature summary says hovering was disabled instead of showing distance and count.
UPDATE `acore_string_locale`
SET `content` = 'Kreaturen in der Nähe (Distanz {}): {} '
WHERE `entry` = 556 AND `locale` = 'deDE'
  AND SHA2(`content`, 256) = '7aee92e822e8f7937ac3b9469676cee9c69f1fed169eb470ba594284bcaa3e34';
-- 562 zhCN: Debug update uses full-width printf remnants instead of GUID, index and value.
UPDATE `acore_string_locale`
SET `content` = 'GUID={} 的更新索引：{}，值：{}。'
WHERE `entry` = 562 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '689eda8d5d1f871b2f0421c6b8ded713ba2223ca0a36a02061c847c0ed5d7063';
-- 566 zhCN: Unsigned field output has a split percent marker and drops the value.
UPDATE `acore_string_locale`
SET `content` = '已将 {} 的字段 {} 设为 uint32 值 {}。'
WHERE `entry` = 566 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '4586ab6ce5e606811693e40d4515e474e1acac1fdcfa3172e5dab3372ebf3c6d';
-- 712 deDE: Queue announcement needs seven arguments but receives five. fmt throws argument not found.
UPDATE `acore_string_locale`
SET `content` = '|cffff0000[Schlachtfeld-Warteschlange]:|r {} -- [{}-{}] [{}/{}]|r'
WHERE `entry` = 712 AND `locale` = 'deDE'
  AND SHA2(`content`, 256) = '041b8b9a79916facf26a1decc0046e8171a42b295bf9d2467f40bd37391dd495';
-- 712 zhCN: Queue announcement needs seven arguments but receives five. fmt throws argument not found.
UPDATE `acore_string_locale`
SET `content` = '|cffff0000[战场排队公告]:|r {} -- [{}-{}] [{}/{}]|r'
WHERE `entry` = 712 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '41e146977afa4e590c24f380647abe401fcb4c3a9adfd809cc080e36b3dba364';
-- 854 deDE: The total mail count prints as literal %I64u.
UPDATE `acore_string_locale`
SET `content` = '| Post: {} gelesen/{} insgesamt'
WHERE `entry` = 854 AND `locale` = 'deDE'
  AND SHA2(`content`, 256) = 'ed918a43434abaff7615514b1d9e0d5f87b78131568cd59824a7aa9a69898bef';
-- 878 zhCN: The account email prints as a literal full-width percent-s token.
UPDATE `acore_string_locale`
SET `content` = '您的电子邮箱是：{}'
WHERE `entry` = 878 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '7bb394a1d6ef144d958bb30b6b6e9d2f559c01275aaa2d31c2192a8a55011e38';
-- 1128 zhCN: Taxi node chat link contains a literal % s fragment and shifts coordinates.
UPDATE `acore_string_locale`
SET `content` = '{} - |cffffffff|Htaxinode:{}|h[{} {}]|h|r（地图：{} X:{} Y:{} Z:{}）'
WHERE `entry` = 1128 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '394b96baa3a75849016daeafb3631ba1662e49dfc3c375fc110761c99e425d39';
-- 1129 zhCN: Taxi node console output contains a literal % s fragment and shifts coordinates.
UPDATE `acore_string_locale`
SET `content` = '{} - {} {}（地图：{} X:{} Y:{} Z:{}）'
WHERE `entry` = 1129 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '650d81b29f0c0ccfd3db1beebb6385250bfd016a35f02125631c1db793c2f421';
-- 1139 zhCN: Player follow output contains obsolete percent tokens instead of name and GUID.
UPDATE `acore_string_locale`
SET `content` = '   跟随玩家 {}（GUID：{}）'
WHERE `entry` = 1139 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = 'd9b963d59b6b1c40e88a341fb251d402e2926d3b99f1fba2f651fe112b94f104';
-- 1140 zhCN: Creature follow output contains obsolete percent tokens instead of name and GUID.
UPDATE `acore_string_locale`
SET `content` = '   跟随生物 {}（GUID：{}）'
WHERE `entry` = 1140 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '1942a6fb07abefc122b9678186c9b6793919a2062fcec56edd559f1c375c6924';
-- 1143 zhCN: Movement flags use full-width printf tokens instead of two flag values.
UPDATE `acore_string_locale`
SET `content` = '目标的移动标志：{}，额外移动标志：{}。'
WHERE `entry` = 1143 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = 'a4db81dc4b3c3b1bc778afdf29cbaa8b12d8a65c6fdc737e125c0c59c410ea70';
-- 1144 zhCN: Updated movement flags use full-width printf tokens instead of two flag values.
UPDATE `acore_string_locale`
SET `content` = '目标的移动标志已设为 {}，额外移动标志已设为 {}。'
WHERE `entry` = 1144 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = 'c9a7f35f00fdd1055663c823423c6a8caa77a482431df5f5b2fb15f8e5b45248';
-- 2014 zhCN: Unassign error prints a full-width percent-d token instead of the ticket ID.
UPDATE `acore_string_locale`
SET `content` = '工单 {} 尚未分配，无法取消分配。'
WHERE `entry` = 2014 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '3d4d2ccd4f441e92047d3d6db14187435a525d5a64748ae3437c334900e43aa1';
-- 5017 deDE: Map lookup appends the raid label directly, leaving the obsolete reset timer slot visible.
UPDATE `acore_string_locale`
SET `content` = '[Schlachtzug]'
WHERE `entry` = 5017 AND `locale` = 'deDE'
  AND SHA2(`content`, 256) = '416cd229a856357381eeba8129723efe5994618d4d14e0de06b3ba5583568cfa';
-- 6613 deDE: GM announcement needs two arguments but receives only the message. fmt throws argument not found.
UPDATE `acore_string_locale`
SET `content` = '|cfff00000[GM-Ankündigung]: {}|r'
WHERE `entry` = 6613 AND `locale` = 'deDE'
  AND SHA2(`content`, 256) = 'ad0806b74a31739664f64bfc508c260d65f6f3da81ff56d8c775ae40a3387983';
-- 30000 zhCN: First-login chat restriction says ready instead of explaining the required play time.
UPDATE `acore_string_locale`
SET `content` = '游戏时间达到 {} 分钟后才能发言。您可以使用队伍和公会聊天。'
WHERE `entry` = 30000 AND `locale` = 'zhCN'
  AND SHA2(`content`, 256) = '0b8c2ac3888c8f2a2406a90d096dee4c0cf7f0de2ee31c637e62c0be01b7f043';

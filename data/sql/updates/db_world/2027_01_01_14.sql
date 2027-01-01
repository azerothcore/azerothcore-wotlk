-- DB update 2027_01_01_13 -> 2027_01_01_14
-- Correct Chinese translations that drop or shift the arguments the core passes, by entry and locale.
-- 130 zhCN: Faction change output stops after flags and drops npcflag and dyflag.
UPDATE `acore_string_locale`
SET `content` = '你将 GUID={} 的阵营改为 {}，标志改为 {}，npcflag 改为 {}，dyflag 改为 {}。'
WHERE `entry` = 130 AND `locale` = 'zhCN';
-- 131 zhCN: Spell flat ID change output drops the target name.
UPDATE `acore_string_locale`
SET `content` = '你修改了 spellflatid={}，val= {}，mark ={}，目标：{}。'
WHERE `entry` = 131 AND `locale` = 'zhCN';
-- 168 zhCN: Teleport location lookup drops the list of found locations.
UPDATE `acore_string_locale`
SET `content` = '找到的地点：\n{}'
WHERE `entry` = 168 AND `locale` = 'zhCN';
-- 206 zhCN: Vendor add-item output drops the extended cost.
UPDATE `acore_string_locale`
SET `content` = '物品 ''{}'' ''{}'' 已加入商人列表，最大数量 ''{}''，刷新时间 ''{}''，扩展消耗 ''{}'''
WHERE `entry` = 206 AND `locale` = 'zhCN';
-- 276 zhCN: Turn object output drops the object link and name.
UPDATE `acore_string_locale`
SET `content` = '游戏对象 |cffffffff|Hgameobject:{}|h[{}]|h|r (GUID: {}) 已转动。'
WHERE `entry` = 276 AND `locale` = 'zhCN';
-- 277 zhCN: Move object output drops the object link and name.
UPDATE `acore_string_locale`
SET `content` = '游戏对象 |cffffffff|Hgameobject:{}|h[{}]|h|r (GUID: {}) 已移动。'
WHERE `entry` = 277 AND `locale` = 'zhCN';
-- 283 zhCN: Delayed mute notice for GMs is written to the muted player; the player name and duration shift (the duration is shown as the reason) and the reason is dropped.
UPDATE `acore_string_locale`
SET `content` = '{} 已禁言 {}，时长 {}，将在该玩家下次登录时生效。原因：{}。'
WHERE `entry` = 283 AND `locale` = 'zhCN';
-- 300 zhCN: Mute notice drops who muted the player and the reason.
UPDATE `acore_string_locale`
SET `content` = '你已被禁言 {}。执行者：{}，原因：{}。'
WHERE `entry` = 300 AND `locale` = 'zhCN';
-- 413 zhCN: Account not found message drops the account name.
UPDATE `acore_string_locale`
SET `content` = '帐户不存在：{}'
WHERE `entry` = 413 AND `locale` = 'zhCN';
-- 423 zhCN: IP ban info drops the reason and who set the ban, and ends in a stray R.
UPDATE `acore_string_locale`
SET `content` = 'IP 地址：{}\n禁止日期：{}\n解除禁止日期：{}\n剩余：{}\n原因：{}\n设置者：{}'
WHERE `entry` = 423 AND `locale` = 'zhCN';
-- 438 zhCN: Item list output drops the guild bank count.
UPDATE `acore_string_locale`
SET `content` = '找到物品 {}: {} ( 库存 {} 邮件 {} 拍卖 {} 公会 {} )'
WHERE `entry` = 438 AND `locale` = 'zhCN';
-- 542 zhCN: NPC info omits Unit Flags 2, so dynamic flags and faction template show the wrong values; it also prints literal quotes.
UPDATE `acore_string_locale`
SET `content` = '单位标志：{}。\n单位标志 2：{}。\n动态标志：{}。\n阵营模板：{}。'
WHERE `entry` = 542 AND `locale` = 'zhCN';

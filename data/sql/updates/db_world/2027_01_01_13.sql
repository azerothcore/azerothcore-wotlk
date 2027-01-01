-- DB update 2027_01_01_12 -> 2027_01_01_13
-- Correct Korean translations that drop or shift the arguments the core passes, by entry and locale.
-- 496 koKR: Remove-item output has 3 of 6 values in a different order, so the item ID is shown as the player.
UPDATE `acore_string_locale`
SET `content` = 'itemID = {}, 수량 = {}을(를) {}(GUID: {}, {})에게서 제거했습니다. 남은 수량: {}'
WHERE `entry` = 496 AND `locale` = 'koKR';
-- 5057 koKR: Set boss state output omits the boss name, so the state values are shifted.
UPDATE `acore_string_locale`
SET `content` = '우두머리 ID {} ({})의 상태를 {} ({})(으)로 설정했습니다.'
WHERE `entry` = 5057 AND `locale` = 'koKR';

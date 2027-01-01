-- DB update 2027_01_01_14 -> 2027_01_01_15
-- Correct the Spanish quest status message that drops the quest ID, by entry and locale.
-- 5089 esES and esMX: Restore the quest ID and introduce the list of reasons.
UPDATE `acore_string_locale`
SET `content` = 'La misión {} no se puede aceptar. Razones:'
WHERE `entry` = 5089 AND `locale` IN ('esES', 'esMX');

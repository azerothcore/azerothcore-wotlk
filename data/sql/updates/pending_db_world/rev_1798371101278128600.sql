-- Mountaineer Stormpike (1343) shows npc_text 1244, not his quest_greeting
DELETE FROM `npc_text_locale` WHERE `ID` = 1244 AND `Locale` IN ('esES', 'esMX');
INSERT INTO `npc_text_locale` (`ID`, `Locale`, `Text0_0`, `Text0_1`) VALUES
(1244, 'esES', '¡Bueno, bueno, si es $gun:una; joven $c! Sin duda has venido porque has oído hablar de mis hazañas en el campo de batalla.$B$BPero no hay tiempo para historias ahora, ¡tenemos cosas muy importantes que hacer! Así que si lo que buscas es la gloria, la suerte te sonríe hoy...', '¡Bueno, bueno, si es $gun:una; joven $c! Sin duda has venido porque has oído hablar de mis hazañas en el campo de batalla.$B$BPero no hay tiempo para historias ahora, ¡tenemos cosas muy importantes que hacer! Así que si lo que buscas es la gloria, la suerte te sonríe hoy...'),
(1244, 'esMX', '¡Bueno, bueno, si es $gun:una; joven $c! Sin duda has venido porque has oído hablar de mis hazañas en el campo de batalla.$B$BPero no hay tiempo para historias ahora, ¡tenemos cosas muy importantes que hacer! Así que si lo que buscas es la gloria, la suerte te sonríe hoy...', '¡Bueno, bueno, si es $gun:una; joven $c! Sin duda has venido porque has oído hablar de mis hazañas en el campo de batalla.$B$BPero no hay tiempo para historias ahora, ¡tenemos cosas muy importantes que hacer! Así que si lo que buscas es la gloria, la suerte te sonríe hoy...');

-- Magistrate Henry Maleb (2276) and Captain Pentigast (5396)
DELETE FROM `quest_greeting_locale` WHERE `ID` IN (2276, 5396) AND `type` = 0 AND `locale` IN ('esES', 'esMX');
INSERT INTO `quest_greeting_locale` (`ID`, `type`, `locale`, `Greeting`, `VerifiedBuild`) VALUES
(2276, 0, 'esES', 'Cuando me ofrecieron por primera vez el título de Magistrado de Costasur, me sentí exaltado por haber ganado tal comisión tan temprano en mi carrera.$B$BPero ahora que estoy aquí, me pregunto si hubiera estado mejor barajando papeles en Ventormenta.', 0),
(2276, 0, 'esMX', 'Cuando me ofrecieron por primera vez el título de Magistrado de Costasur, me sentí exaltado por haber ganado tal comisión tan temprano en mi carrera.$B$BPero ahora que estoy aquí, me pregunto si hubiera estado mejor barajando papeles en Ventormenta.', 0),
(5396, 0, 'esES', 'La Alianza tiene mucho interés en Desolace, y nuestro dominio aquí es inestable.$B$B¿Nos ayudarías?', 0),
(5396, 0, 'esMX', 'La Alianza tiene mucho interés en Desolace, y nuestro dominio aquí es inestable.$B$B¿Nos ayudarías?', 0);

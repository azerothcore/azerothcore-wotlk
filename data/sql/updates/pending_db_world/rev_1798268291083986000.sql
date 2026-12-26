-- Vortex (55853) now uses the target passed by the instance script, so its implicit target condition is obsolete
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceGroup` = 1 AND `SourceEntry` = 55853 AND `SourceId` = 0;

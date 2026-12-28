-- Vortex: target condition no longer needed
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceGroup` = 1 AND `SourceEntry` = 55853 AND `SourceId` = 0;

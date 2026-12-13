-- DB update 2026_12_08_08 -> 2026_12_08_09
--
-- Bloodmyst Isle: remove the 38 unpooled legacy Tin / Silver Vein spawns (VerifiedBuild 0, phaseMask 255).
-- 2021_03_16_00 added them to pool 11646 "Mineral Veins - Bloodmyst Isle"; 2021_12_06_03 deleted that pool,
-- its pool_gameobject rows and the Copper Veins, then re-created pool 11646 with only the Copper Veins, so
-- these are left unpooled and always up (respawn 300 s) on top of the sniffed Tin / Silver location pools
-- 15000-15030 that now cover the island.
-- Most of them sit 1-8 yd from a sniffed vein; the distance to the nearest sniffed vein of the same ore is
-- given per spawn.
DELETE FROM `gameobject` WHERE `id` = 1732 AND `guid` IN ( -- Tin Vein
2134621, -- 3.5 yd from 210723 (pool 15026)
2134622, -- 4.2 yd from 210720 (pool 15023)
2134628, -- 1.2 yd from 210714 (pool 15017)
2134629, -- 2.7 yd from 210721 (pool 15024)
2134630, -- 5.2 yd from 210703 (pool 15006)
2134641, -- 3.7 yd from 210699 (pool 15002)
2134642, -- 177.2 yd from 210699 (pool 15002)
2134644, -- 324.9 yd from 210721 (pool 15024)
2134650, -- 3.6 yd from 210705 (pool 15008)
2134655, -- 2.2 yd from 210709 (pool 15012)
2134657, -- 2.7 yd from 210698 (pool 15001)
2134660, -- 3 yd from 210697 (pool 15000)
2134668, -- 4.3 yd from 210700 (pool 15003)
2134671, -- 3 yd from 210725 (pool 15028)
2134672, -- 3.5 yd from 210724 (pool 15027)
2134677, -- 4.1 yd from 210726 (pool 15029)
2134679, -- 4.4 yd from 210704 (pool 15007)
2134688, -- 3 yd from 210712 (pool 15015)
2134692, -- 5.3 yd from 210713 (pool 15016)
2134694, -- 2.7 yd from 210719 (pool 15022)
2134697, -- 6.2 yd from 210717 (pool 15020)
2134699, -- 3.6 yd from 210702 (pool 15005)
2134703, -- 6.4 yd from 210722 (pool 15025)
2134709, -- 3.4 yd from 210708 (pool 15011)
2134710, -- 2.3 yd from 210710 (pool 15013)
2134717, -- 3 yd from 210711 (pool 15014)
2134718, -- 6.1 yd from 210727 (pool 15030)
2134719, -- 2.2 yd from 210715 (pool 15018)
2134727 -- 3.3 yd from 210707 (pool 15010)
);
DELETE FROM `gameobject` WHERE `id` = 1733 AND `guid` IN ( -- Silver Vein
120363, -- 97.4 yd from 210753 (pool 15025)
2134646, -- 7.6 yd from 210749 (pool 15021)
2134666, -- 10.9 yd from 210728 (pool 15000)
2134686, -- 4.6 yd from 210747 (pool 15019)
2134687, -- 20.6 yd from 210755 (pool 15027)
2134698, -- 28.6 yd from 210734 (pool 15006)
2134701, -- 21.6 yd from 210754 (pool 15026)
2134730, -- 37.6 yd from 210750 (pool 15022)
2134738 -- 41.7 yd from 210751 (pool 15023)
);

-- MySQL dump 10.13  Distrib 8.4.3, for Win64 (x86_64)
--
-- Host: localhost    Database: acore_world
-- ------------------------------------------------------
-- Server version	8.4.3

/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!50503 SET NAMES utf8mb4 */;
/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;

--
-- Table structure for table `spawn_group_entry`
--

DROP TABLE IF EXISTS `spawn_group_entry`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `spawn_group_entry` (
  `groupId` int unsigned NOT NULL COMMENT 'spawn_group_template.groupId',
  `spawnType` tinyint unsigned NOT NULL COMMENT '0 = creature, 1 = gameobject',
  `entry` int unsigned NOT NULL COMMENT 'creature_template.entry or gameobject_template.entry',
  `minCount` int unsigned NOT NULL DEFAULT '0' COMMENT 'Members that take this entry before any random pick',
  `maxCount` int unsigned NOT NULL DEFAULT '0' COMMENT 'Members that can hold this entry at once, 0 = no limit',
  `chance` float NOT NULL DEFAULT '0' COMMENT 'Percent, 0 = equal odds among the entries left',
  PRIMARY KEY (`groupId`,`spawnType`,`entry`),
  CONSTRAINT `spawn_group_entry_chk_1` CHECK ((`chance` between 0 and 100))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Entry limits of spawn group members';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `spawn_group_entry`
--

LOCK TABLES `spawn_group_entry` WRITE;
/*!40000 ALTER TABLE `spawn_group_entry` DISABLE KEYS */;
INSERT INTO `spawn_group_entry` VALUES
(105,0,11371,1,0,0),
(105,0,11372,1,0,0);
/*!40000 ALTER TABLE `spawn_group_entry` ENABLE KEYS */;
UNLOCK TABLES;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;

-- Dump completed on 2026-12-27  1:38:53

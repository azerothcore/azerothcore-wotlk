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
-- Table structure for table `creature_movement_override`
--

DROP TABLE IF EXISTS `creature_movement_override`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `creature_movement_override` (
  `SpawnId` int unsigned NOT NULL DEFAULT '0',
  `Ground` tinyint unsigned DEFAULT NULL,
  `Swim` tinyint unsigned DEFAULT NULL,
  `Flight` tinyint unsigned DEFAULT NULL,
  `Rooted` tinyint unsigned DEFAULT NULL,
  `Chase` tinyint unsigned DEFAULT NULL,
  `Random` tinyint unsigned DEFAULT NULL,
  `InteractionPauseTimer` int unsigned DEFAULT NULL COMMENT 'Time (in milliseconds) during which creature will not move after interaction with player',
  PRIMARY KEY (`SpawnId`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `creature_movement_override`
--

LOCK TABLES `creature_movement_override` WRITE;
/*!40000 ALTER TABLE `creature_movement_override` DISABLE KEYS */;
INSERT INTO `creature_movement_override` VALUES
(74081,NULL,NULL,1,NULL,NULL,NULL,NULL),
(74082,NULL,NULL,1,NULL,NULL,NULL,NULL),
(102799,NULL,NULL,1,NULL,NULL,NULL,NULL),
(106339,1,1,2,0,0,0,NULL),
(106340,1,1,2,0,0,0,NULL),
(107036,NULL,NULL,1,NULL,NULL,NULL,NULL),
(107054,NULL,NULL,1,NULL,NULL,NULL,NULL),
(107107,NULL,NULL,1,NULL,NULL,NULL,NULL),
(117664,1,0,1,0,0,0,NULL),
(117670,1,0,1,0,0,0,NULL),
(117671,1,0,1,0,0,0,NULL),
(117672,1,0,1,0,0,0,NULL),
(117677,1,0,1,0,0,0,NULL),
(125724,1,1,2,0,0,0,NULL),
(130896,1,0,1,0,0,0,NULL),
(132694,NULL,NULL,1,NULL,NULL,NULL,NULL),
(132696,NULL,NULL,1,NULL,NULL,NULL,NULL),
(132708,NULL,NULL,1,NULL,NULL,NULL,NULL),
(132711,NULL,NULL,1,NULL,NULL,NULL,NULL),
(132719,NULL,NULL,1,NULL,NULL,NULL,NULL),
(132877,NULL,NULL,1,NULL,NULL,NULL,NULL),
(132879,NULL,NULL,1,NULL,NULL,NULL,NULL),
(132880,NULL,NULL,1,NULL,NULL,NULL,NULL),
(139476,1,0,1,0,0,0,NULL),
(1971380,1,1,2,0,0,0,NULL);
/*!40000 ALTER TABLE `creature_movement_override` ENABLE KEYS */;
UNLOCK TABLES;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;

-- Dump completed on 2026-12-27  1:37:22

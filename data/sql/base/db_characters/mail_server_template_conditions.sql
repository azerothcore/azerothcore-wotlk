-- MySQL dump 10.13  Distrib 8.4.3, for Win64 (x86_64)
--
-- Host: localhost    Database: acore_characters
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
-- Table structure for table `mail_server_template_conditions`
--

DROP TABLE IF EXISTS `mail_server_template_conditions`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `mail_server_template_conditions` (
  `id` int unsigned NOT NULL AUTO_INCREMENT,
  `templateID` int unsigned NOT NULL,
  `conditionType` enum('Level','PlayTime','Quest','Achievement','Reputation','Faction','Race','Class','AccountFlags') CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `conditionValue` int unsigned NOT NULL,
  `conditionState` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`id`),
  KEY `fk_mail_template_conditions` (`templateID`),
  CONSTRAINT `fk_mail_template_conditions` FOREIGN KEY (`templateID`) REFERENCES `mail_server_template` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB AUTO_INCREMENT=27 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `mail_server_template_conditions`
--

LOCK TABLES `mail_server_template_conditions` WRITE;
/*!40000 ALTER TABLE `mail_server_template_conditions` DISABLE KEYS */;
INSERT INTO `mail_server_template_conditions` VALUES
(1,14646,'Race',1,0),
(2,14646,'Class',1503,0),
(3,14646,'AccountFlags',4,0),
(4,14647,'Race',68,0),
(5,14647,'Class',1503,0),
(6,14647,'AccountFlags',4,0),
(7,14648,'Race',8,0),
(8,14648,'Class',1503,0),
(9,14648,'AccountFlags',4,0),
(10,14649,'Race',130,0),
(11,14649,'Class',1503,0),
(12,14649,'AccountFlags',4,0),
(13,14650,'Race',32,0),
(14,14650,'Class',1503,0),
(15,14650,'AccountFlags',4,0),
(16,14651,'Race',16,0),
(17,14651,'Class',1503,0),
(18,14651,'AccountFlags',4,0),
(19,20938,'Race',512,0),
(20,20938,'Class',1503,0),
(21,20938,'AccountFlags',4,0),
(22,22888,'Race',1024,0),
(23,22888,'Class',1503,0),
(24,22888,'AccountFlags',4,0),
(25,39713,'Class',32,0),
(26,39713,'AccountFlags',4,0);
/*!40000 ALTER TABLE `mail_server_template_conditions` ENABLE KEYS */;
UNLOCK TABLES;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;

-- Dump completed on 2026-12-27  1:39:37

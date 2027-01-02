-- DB update 2027_01_01_22 -> 2027_01_02_00
--
DELETE FROM `command` WHERE `name` = 'character deleted account list';
INSERT INTO `command` (`name`, `security`, `help`) VALUES
('character deleted account list', 3, 'Syntax: .character deleted account list $account\r\n\r\nShows a list with the deleted characters of one account, newest first.\r\n$account is an account name or an account id. An id also works if the account no longer exists. If a name and an id match different accounts, the name is used.');

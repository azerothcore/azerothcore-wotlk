-- DB update 2026_12_27_01 -> 2026_12_27_02
-- Limits per second for requests that need more work, the packets above the limit are dropped (policy 5)
DELETE FROM `antidos_opcode_policies` WHERE `Opcode` IN (98, 137, 151, 393, 398, 797, 860, 861, 878, 881, 1006, 1023);
INSERT INTO `antidos_opcode_policies` (`Opcode`, `Policy`, `MaxAllowedCount`) VALUES
(98, 5, 20),   -- CMSG_WHO
(137, 5, 10),  -- CMSG_GUILD_ROSTER
(151, 4, 20),  -- CMSG_JOIN_CHANNEL (waits, as the client needs the answer)
(393, 5, 50),  -- CMSG_QUESTGIVER_ACCEPT_QUEST
(398, 5, 50),  -- CMSG_QUESTGIVER_CHOOSE_REWARD
(797, 5, 5),   -- CMSG_RESET_INSTANCES
(860, 5, 5),   -- CMSG_LFG_JOIN
(861, 5, 5),   -- CMSG_LFG_LEAVE
(878, 5, 10),  -- CMSG_LFD_PLAYER_LOCK_INFO_REQUEST
(881, 5, 10),  -- CMSG_LFD_PARTY_LOCK_INFO_REQUEST
(1006, 5, 20), -- MSG_GUILD_BANK_LOG_QUERY
(1023, 5, 10); -- MSG_GUILD_EVENT_LOG_QUERY

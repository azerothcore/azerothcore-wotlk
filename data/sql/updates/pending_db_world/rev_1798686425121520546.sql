-- Limits per second for the voice chat requests, most of them are answered to every member of the channel
DELETE FROM `antidos_opcode_policies` WHERE `Opcode` IN (943, 972, 973, 974, 975, 979, 982, 983, 987, 988, 989, 990);
INSERT INTO `antidos_opcode_policies` (`Opcode`, `Policy`, `MaxAllowedCount`) VALUES
(943, 4, 10), -- CMSG_VOICE_SESSION_ENABLE (waits, the last one holds the player's settings)
(972, 5, 10), -- CMSG_CHANNEL_SILENCE_VOICE
(973, 5, 10), -- CMSG_CHANNEL_SILENCE_ALL
(974, 5, 10), -- CMSG_CHANNEL_UNSILENCE_VOICE
(975, 5, 10), -- CMSG_CHANNEL_UNSILENCE_ALL
(979, 4, 10), -- CMSG_SET_ACTIVE_VOICE_CHANNEL (waits, the last one is the channel the player speaks on)
(982, 5, 10), -- CMSG_CHANNEL_VOICE_ON
(983, 5, 10), -- CMSG_CHANNEL_VOICE_OFF
(987, 5, 10), -- CMSG_ADD_VOICE_IGNORE
(988, 5, 10), -- CMSG_DEL_VOICE_IGNORE
(989, 5, 10), -- CMSG_PARTY_SILENCE
(990, 5, 10); -- CMSG_PARTY_UNSILENCE

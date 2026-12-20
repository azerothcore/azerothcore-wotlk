-- DB update 2026_12_08_11 -> 2026_12_08_12
-- DropPacket AntiDOS policies for account data opcodes (above max 8 types synced at login/logout)
DELETE FROM `antidos_opcode_policies` WHERE `Opcode` IN (522, 523);
INSERT INTO `antidos_opcode_policies` (`Opcode`, `Policy`, `MaxAllowedCount`) VALUES
(522, 5, 16),
(523, 5, 16);

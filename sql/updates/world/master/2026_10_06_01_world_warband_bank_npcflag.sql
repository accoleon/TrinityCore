-- Item 346 phase 3a: let bankers offer the account-wide warband bank.
-- Verbatim from the stefalwow fork's Warband_bank_world.sql: every template that already has
-- UNIT_NPC_FLAG_BANKER (0x20000) also gets UNIT_NPC_FLAG_ACCOUNT_BANKER (0x4), which is what
-- makes the client send CMSG_BANKER_ACTIVATE with PlayerInteractionType::AccountBanker.
UPDATE creature_template SET npcflag = npcflag | 0x4 WHERE npcflag & 0x20000;

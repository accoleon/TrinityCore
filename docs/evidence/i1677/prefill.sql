-- slice auth DB only: drop the empty (character-less, reusable) game accounts of BOT@BOT, then one placeholder at index 254.
DELETE a FROM account a WHERE a.battlenet_account = 2 AND a.id NOT IN (1,2,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43);
DELETE FROM realmcharacters WHERE acctid NOT IN (SELECT id FROM account);
INSERT INTO account (username, salt, verifier, reg_mail, email, joindate, battlenet_account, battlenet_index)
  SELECT '2#254', salt, verifier, reg_mail, email, NOW(), 2, 254 FROM account WHERE id = 4;
SELECT COUNT(*), MAX(battlenet_index) FROM account WHERE battlenet_account = 2;

# Item 1890: group_member hand-over writes made order-independent (slice i1890a)

Change: CHAR_DEL_GROUP_MEMBER is `DELETE ... WHERE memberGuid = ? AND guid = ?` (callers: Group::LoadMemberFromDB orphan cleanup,
Group::RemoveMember; both bind m_dbStoreId). CHAR_INS_GROUP_MEMBER is an upsert (`ON DUPLICATE KEY UPDATE`). Other group_member writers:
UPD_GROUP_MEMBER_SUBGROUP/FLAG (by memberGuid, unchanged), DEL_GROUP_MEMBER_ALL (by group guid, disband), GroupMgr startup cleanups.
Run: three waves of ten concurrent Den of Nalorakk finder parties (den10-after.stage from i1897a, den10-c/-d renamed copies): 30 hand-overs,
every new group had 5 rows with its own guid, 0 `Duplicate entry`, 30/30 parties killed Nalorakk, all 30 groups disbanded with no orphan rows.
`handover.check` passes. Raw logs: wowmidnight-runtime/evidence/i1890a/ (chg-DBErrors.log md5 14d32572153bec0f7a6feab41867ac7e, chg-encounters.txt).

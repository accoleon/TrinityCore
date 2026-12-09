# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run19-lfr-button/`

| file | md5 | what |
|---|---|---|
| 20261209-084712-before-groupfinder.png | df9a38bfdd81df98759e9e90b06a52e2 | before: Group Finder on the unfixed binary (13454522a2), Raid Finder button greyed |
| 20261209-091736-raidfinder-dropdown.png | 3273e0335984b81a70dfedb83ab8f5f0 | SMSG_PAST_TIME_EVENTS sent, wing list in SMSG_LFG_PLAYER_INFO not sent: the raid finder dropdown, The Venomous Abyss header and its four wings |
| 20261209-092758-groupfinder-after.png | 3c3ff7e20dd479f5e96db257650cca0e | after (b483916d33): Group Finder, Raid Finder button enabled (`lfr-button.test` shot) |
| 20261209-092801-raidfinder-list.png | 97a81c64dc5627184407d7da1af93206 | after: the raid finder dropdown opened by a click (`lfr-button.test` shot) |
| lfr-button-20261209T172701Z.wth.log | 5b9ba8efdc0dae3e53f4888eb4bbbe8e | `run-test lfr-button.test` request/reply log (exit 0) |
| lfr-button-run-test.log | 91f5eb3e5969bf6f26a6670e60c5bec3 | `run-test lfr-button.test` stdout (exit 0) |
| opcodes-window.log | 738928ee6ebef45b85a9f210ee43bfc5 | opcode trace: SMSG_PAST_TIME_EVENTS (size 136 = 4 + 33 x 4), CMSG_DF_JOIN/LEAVE, SMSG_LFG_PLAYER_INFO |
| server-andra-window.log | 65d6db2d75ec8017c3509121c26687df | Server.log lines naming Andra in the acceptance boot (WTH replies, DF join/leave, proposals) |

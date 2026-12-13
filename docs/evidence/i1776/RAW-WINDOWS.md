# Raw windows (not in the tree)

Archive root: `stacks/evidence-archive-2026-12-12/docs/evidence/i1776/` (`bots-events.sqlite` is a `VACUUM INTO` copy;
`Server.log` is the whole boot's log). Encounter id -> instance id per side.

| set | path | file | md5 | encounter -> instance |
|---|---|---|---|---|
| A before (run 2) | A-before | bots-events.sqlite | 1cdedb33c3b6166d3f299fd54617a455 | 16->5, 17->10, 18->6, 19->12, 20->1, 21->7, 22->3, 23->15, 24->4, 25->8, 26->11, 27->9, 28->2, 29->13, 30->14, 47->16 |
| A before | A-before | Server.log | d760f23db8e42246b50d73e12e27bf94 | |
| A after (run 4) | A-after | bots-events.sqlite | 7e0b51f6256e65e170a666f3e4b2ebe3 | 55->10, 56->14, 57->18, 58->17, 59->15, 60->7, 61->16, 62->20, 63->8, 64->6, 65->9, 66->11, 67->21, 68->12, 69->19, 70->13 |
| A after | A-after | Server.log | 37fbfb89a034a0dac113c575e467c019 | |
| B before (run 3) | B-before | bots-events.sqlite | ff2af8ad3f9d322b1942a213fad777d5 | 48->2, 49->3, 50->4, 51->1, 52->5 |
| B before | B-before | Server.log | a02488cfc17c3586fcbed6ca5ac707fd | |
| B before2 (run 6) | B-before2 | bots-events.sqlite | 0efc0251ae14684299218b9e67d8c48a | 88->16, 89->17, 90->18, 91->19, 92->20 |
| B before2 | B-before2 | Server.log | 2fe2ef274d89b1e766708d3b2d1f631c | |
| B before3 (run 6) | B-before3 | bots-events.sqlite | 2713fd67ba13163f308704c33b8c16ff | 93->22, 94->24, 95->21, 96->25, 97->23 |
| B before3 | B-before3 | Server.log | 9375056a597f41e2b8c3544c3c60ac4c | |
| B after (run 5) | B-after | bots-events.sqlite | 5833aaf09b3f8f0027ad20c0e21067d0 | 78->10, 79->6, 80->8, 81->7, 82->9 |
| B after | B-after | Server.log | 3db852436702564a46ee88fde139d8a9 | |
| B after2 (run 5) | B-after2 | bots-events.sqlite | cc1071cdfd1aed4cf0f4d642b9de7a78 | 83->13, 84->15, 85->12, 86->11, 87->14 |
| B after2 | B-after2 | Server.log | f6aad1f3e40dbb21b53804db2635ee32 | |

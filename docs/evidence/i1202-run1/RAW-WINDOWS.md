# i1202-run1 raw windows

Archived under `stacks/evidence-archive-2026-12-02/docs/evidence/i1202-run1/` (cited by path + md5, not committed).

| file | md5 | lines/bytes | what |
|---|---|---|---|
| bots-events-i1202-final.sqlite | 4b1deadab2e3df2bb59e09f0e8faf792 | 3960832 bytes | slice bot event log at the end of the run (nav_path and cut rows) |
| trace-Server.log.2026-12-02_17-14-32.txt | 7dafb9b07372bb49ab04cb21b5aff7a6 | 13 lines | TRACE i1202 lines, trace build before the fix: fresh navpath from (-248.8,2128.6) to the courtyard (cut only at 224824) |
| trace-Server.log.2026-12-02_17-15-53.txt | 6f518c4de378732c09b0aa2e39386a71 | 19 lines | TRACE i1202 lines, trace build before the fix: navpathseq reproduction (seq2 cut at 224812) and the corridor -> cell getCost counts |
| trace-Server.log.2026-12-02_17-19-58.txt | 81382196de27ea8961f245fefb61c6ca | 29 lines | TRACE i1202 lines, trace build before the fix: per-step getCost door hits (one crossing charged 2-4 times) |
| trace-Server.log.txt | 9e9263dfa8c51f825f6f6d07b97b7c44 | 132 lines | TRACE i1202 lines, fix + trace build: navpath pairs, navpathseq (seq2 rebuilt, cut only at 224824), model bounds |

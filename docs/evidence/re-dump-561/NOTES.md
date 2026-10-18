# Item 561: Wow.exe runtime dump (slice re561)

dump_access: ok (route 1: `docker exec --privileged wow-re561-client python3 /tmp/dumper.py <phase>`; read-only open of /proc/<pid>/mem, no ptrace attach)
text_plaintext_share_charlist: 100.00%
text_plaintext_share_world: 100.00%

- Wine pid 419 (`Z:/game/_retail_/Wow.exe -config Config.wtf`), base 0x140000000 (MZ confirmed), SizeOfImage 0x7353000 (120,926,208 B).
- Plaintext share = share of 4 KiB .text pages with Shannon entropy < 7.2. In memory .text entropy is 6.747 (disk: 8.00); 99.59% of its bytes differ from disk. Code sanity: 67,540 hits of 48 89 5C 24, 201,918 of CC CC CC CC. So .text is already fully decrypted at the character list; decryption is not lazy (charlist and world dumps have identical .text measures).
- Gaps (unreadable/unmapped pages written as zero): none in either phase (gaps-*.txt empty).
- Staging: `.server info` at charlist ("Server uptime: 45 Seconds", rev 06456cbc87b0) just before the charlist dump. `.gps` does not exist as a console command ("Command 'gps' does not exist"); enter-world + 60 s then the world dump instead (in world: Andra online).
- Files (NOT committed, in /home/accoleon/wowmidnight/stacks/active/re561/re-dump/): image-charlist.bin, image-world.bin, image-world-fixed.exe (section headers PointerToRawData=VA, SizeOfRawData=VirtualSize, FileAlignment=SectionAlignment, SizeOfHeaders=0x1000; starts with MZ; `uv run --with pefile` parses 7 sections), maps-{charlist,world}.txt, loader-{charlist,world}.txt (grep "oader" of maps: matched only wine64-preloader; Wow_loader.dll is not a named mapping in maps, it lives inside the Wow.exe image or anonymous PE memory - left for Ghidra), gaps-*.txt, measure-*.txt, sha256.txt.
- Scripts: dump.sh (driver; python dumper inlined), measure.py.

## sha256
```
e8af97d3fd895a9a425bdd57870e8bf943e0fe1ed9fc23118ea0e0ae846462dd  image-charlist.bin
91ea920492046036359e550d049c3d089c77cb4851d879ffc6abadf3ce9e075e  image-world.bin
2861fe6ee35243c08c843ebb212eb5bf9ed6b49def76e0f0770de84d2e8c27ef  image-world-fixed.exe
```
## measure output, charlist
```
SizeOfImage=0x7353000 dumplen=0x7353000
section VirtSize entropy plaintext4K% diff_vs_disk%
.text      62234508  6.747 100.00%  99.59% (diff over 62234508 B on-disk raw)
.rdata     12712162  6.452  89.72%   0.02% (diff over 12712162 B on-disk raw)
.data      42394977  1.138  99.98%   5.18% (diff over 2305536 B on-disk raw)
.pdata      2809368  7.155 100.00%   0.00% (diff over 2809368 B on-disk raw)
_RDATA       140512  6.037  85.71%   0.00% (diff over 140512 B on-disk raw)
.rsrc        191792  6.998  48.94%   0.00% (diff over 191792 B on-disk raw)
.reloc       427064  5.488 100.00%   0.00% (diff over 427064 B on-disk raw)
.text 48895C24 hits=67540 CCCCCCCC hits=201918
text_plaintext_share: 100.00%
```
## measure output, world
```
SizeOfImage=0x7353000 dumplen=0x7353000
section VirtSize entropy plaintext4K% diff_vs_disk%
.text      62234508  6.747 100.00%  99.59% (diff over 62234508 B on-disk raw)
.rdata     12712162  6.452  89.72%   0.02% (diff over 12712162 B on-disk raw)
.data      42394977  1.218  99.98%   5.44% (diff over 2305536 B on-disk raw)
.pdata      2809368  7.155 100.00%   0.00% (diff over 2809368 B on-disk raw)
_RDATA       140512  6.037  85.71%   0.00% (diff over 140512 B on-disk raw)
.rsrc        191792  6.998  48.94%   0.00% (diff over 191792 B on-disk raw)
.reloc       427064  5.488 100.00%   0.00% (diff over 427064 B on-disk raw)
.text 48895C24 hits=67540 CCCCCCCC hits=201918
text_plaintext_share: 100.00%
wrote image-world-fixed.exe
```
Note: .data diff counts only the 2,305,536 raw bytes present on disk (rest is BSS). .rdata/.pdata/.reloc equal disk: only .text is encrypted on disk.

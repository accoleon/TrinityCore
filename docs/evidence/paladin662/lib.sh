# . lib.sh (repo root, zsh/bash). Andra in world, GM on, What's New dialog closed (key Escape), dummy 87318 in range.
O=tools/observe/observe; SL=slice-paladin662
C(){ ./client.sh $SL "$@"; }
T(){ C type "$1" >/dev/null 2>&1; sleep "${2:-1}"; }
# STAGE <stacks> : clear staging auras, n stacks of 433674 (self), holy power 5, target dummy
STAGE(){ T "/target Andra"; T ".unaura 433674"; T ".unaura 433732"; T ".unaura 1246643"; T ".unaura 427441"
  T "/run for i=1,$1 do SendChatMessage('.aura 433674','SAY') end" 5
  T ".modify power holypower 5"; T "/target Dungeoneer" 1; }  # Andra must stand within range of 87318 (.go xyz 3840 -4041 27 1116)
# R <tag> : server-side aura stacks (saveall + character_aura) + holy power, one line
R(){ $O $SL console saveall >/dev/null; local s=""; for i in 433674 433732 427441 1246643; do
  r=$($O $SL db "SELECT stackCount FROM character_aura WHERE guid=4 AND spell=$i" | tail -n +2); s="$s a$i=${r:-none}"; done
  hp=$($O $SL db "SELECT power2 FROM characters WHERE guid=4" | tail -n +2); echo "P662 $1$s hp=$hp"; }
# CASTB <readySpell> <tag> : path (b): ready aura (20 s GM aura), wait for the client override, key 1 = Hammer of Light, read
CASTB(){ T ".aura $1" 5; C key 1 >/dev/null 2>&1; sleep 2; R "$2"; }
# CASTA <tag> : path (a): Divine Toll (slot 1, no ready aura) put on cooldown, its Light's Guidance ready aura removed, wait 6 s, read
CASTA(){ T "/target Andra"; T ".unaura 1246643"; T ".cooldown" 1; C key 1 >/dev/null 2>&1; sleep 7; T "/target Andra"; T ".unaura 1246643"; T ".unaura 427441"; T "/target Dungeoneer"; sleep 6; R "$1"; }
# PRESS : key 1 until the server shows the cast happened (Hammer of Light hit count rises); the first key after typed chat is often lost
HITS(){ $O $SL logs --grep 'Hammer of Light 427453 hit: caster Andra target Dungeoneer' --match count | tail -1 | cut -f1; }
PRESS(){ local h=$(HITS); for n in 1 2 3; do if [ -n "$RET" ]; then T "/cast Wake of Ashes" 3; else C key 1 >/dev/null 2>&1; sleep 3; fi; [ "$(HITS)" -gt "$h" ] && return 0; done; return 1; }
# RUNB <ready> <tag> : the observable-1 sequence: 60 stacks + ready aura -> HoL#1 -> (HP forced to 2) -> HoL#2 must be free
RUNB(){ STAGE 60; R "$2 staged"; T ".aura $1" 5; PRESS; sleep 1; R "$2 after_hol1"
  T ".modify power holypower 2" 1; sleep 1; R "$2 hp_forced_2"; PRESS; sleep 1; R "$2 after_hol2_free"; sleep 3; R "$2 after_hol2_free +3s"; }

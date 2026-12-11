"""Sum the ranged bots' idle from walking-add shares and stand releases (share_oor + no_slot) over idle.py --json files,
with the shares beyond cast range (spread events at more than 41 yd whose target the bot then refused out of range)."""
import json
import sys

for path in sys.argv[1:]:
    d = json.load(open(path))
    ranged = [b for b in d['bots'] if b['kind'] == 'ranged']
    healer = [b for b in d['bots'] if b['kind'] == 'healer']
    share = sum(b['idle']['share_oor'] for b in ranged)
    slot = sum(b['idle']['no_slot'] for b in ranged)
    print(f"{path.rsplit('/', 1)[-1]:24} enc {d['encounter']:3} {d['duration_s']:6.1f} s  ranged share_oor {share:5.1f}  "
          f"no_slot {slot:5.1f}  sum {share + slot:5.1f}  amani_oor_refusals {sum(b['oor_refusals']['amani'] for b in ranged)}  "
          f"assigned_beyond_range {sum(len(b.get('shares_assigned_beyond_range', [])) for b in ranged)}  "
          f"out_of_range_shares {sum(len(b.get('shares_out_of_range', [])) for b in ranged)}  "
          f"healer stand_walk {sum(b['idle']['stand_walk'] for b in healer):5.1f} hazard {sum(b['idle']['hazard'] for b in healer):5.1f}")

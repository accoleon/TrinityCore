"""base.py: the replay of i1903nv with this branch's tree and its own work directory."""
import sys
from pathlib import Path
TREE = Path(__file__).resolve().parents[4]; W = '/home/accoleon/wowmidnight-runtime/evidence/i1903pl/w'
sys.path.append(str(TREE / 'docs/evidence/i1903nv/readers'))
import fights; fights.W = W
import replay as R
R.W = W; R.TREE = TREE; R.SRC = TREE / 'src/server/game/Bots'

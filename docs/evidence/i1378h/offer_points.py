"""Which zones the Hunt Table's map points allow for each hunt quest: AdventureMapPOI -> PlayerCondition ->
WorldStateExpression, a comparison of the target's offer world state with 3 * (zone - 1) + difficulty.

usage: offer_points.py <slice>     prints every row of prey_hunt_target without a point, and points without a row
"""
import collections, re, subprocess, sys
ROOT = '/home/accoleon/wowmidnight/'


def rows(table, where):
    return subprocess.run([ROOT + 'dev-tools/wowdb2/bin/wowdb2', 'find', table, '--where', where], capture_output=True, text=True).stdout


def get(table, i):
    return subprocess.run([ROOT + 'dev-tools/wowdb2/bin/wowdb2', 'get', table, '--id', str(i)], capture_output=True, text=True).stdout


sql = "SELECT QuestID, Difficulty, TargetIndex, Zone FROM prey_hunt_target"
out = subprocess.run([ROOT + 'tools/observe/observe', sys.argv[1], 'db', '--database', 'world', sql], capture_output=True, text=True, cwd=ROOT).stdout
have = collections.defaultdict(set)
for line in out.splitlines()[1:]:
    quest, difficulty, index, zone = map(int, line.split())
    have[quest, difficulty, index].add(zone)
for (quest, difficulty, index), zones in sorted(have.items(), key=lambda a: (a[0][1], a[0][2])):
    points = set()
    for condition in re.findall(r'PlayerConditionID=(\d+)', rows('AdventureMapPOI', f'QuestID={quest}')):
        expression = re.search(r'WorldStateExpressionID\s+(\d+)', get('PlayerCondition', condition))
        text = re.search(r'Expression\s+([0-9A-F]+)', get('WorldStateExpression', expression[1])) if expression else None
        if not text:
            continue
        # enabled, world state, id, no arithmetic, equal, constant, value
        raw = bytes.fromhex(text[1])
        value = int.from_bytes(raw[9:13], 'little')
        points.add(((value - 1) // 3 + 1, (value - 1) % 3 + 1, int.from_bytes(raw[2:6], 'little') - 28969))
    allowed = {z for z, d, i in points if d == difficulty and i == index}
    odd = sorted(p for p in points if p[1] != difficulty or p[2] != index)
    print(quest, 'difficulty', difficulty, 'index', index, 'rows', sorted(zones), 'points', sorted(allowed), 'SAME' if allowed == zones else 'DIFFERENT', odd or '')

"""One worldserver console line of the slice, and the numbers of a `bots cast` answer."""
import re
import subprocess

OBSERVE = '/home/accoleon/wowmidnight/tools/observe/observe'


def con(line, stack='i1903gc'):
    run = subprocess.run([OBSERVE, stack, 'console', line], capture_output=True, text=True)
    return (run.stdout + run.stderr).strip()


def cast(bot, spell, target='self', hp=None):
    """(result, health before, max before, health after, max after) of one `bots cast`."""
    out = con(f'bots cast {bot} {spell} {target}' + (f' {hp}' if hp else ''))
    match = re.search(r'result (\d+) \| before: \S+ hp (\d+)/(\d+).*?after: \S+ hp (\d+)/(\d+)', out)
    return tuple(map(int, match.groups())) if match else out

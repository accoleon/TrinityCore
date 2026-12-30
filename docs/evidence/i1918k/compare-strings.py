#!/usr/bin/env python3
"""The string literals of every C++ file the branch touches, before and after, as two multisets.

usage: compare-strings.py TREE BASE_REV"""
import collections, re, subprocess, sys

TREE, BASE = sys.argv[1], sys.argv[2]
TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|\'(?:\\.|[^\'\\])+\'|("(?:\\.|[^"\\\n])*")', re.S)

def literals(text):
    text = re.sub(r'(?m)^\s*#include .*$', '', text)
    return collections.Counter(m.group(1) for m in TOKEN.finditer(text) if m.group(1))

files = subprocess.check_output(['git', '-C', TREE, 'diff', '--no-renames', '--name-only', BASE, '--', 'src'], text=True).split()
before, after = collections.Counter(), collections.Counter()
for path in files:
    old = subprocess.run(['git', '-C', TREE, 'show', f'{BASE}:{path}'], capture_output=True, text=True)
    if not old.returncode:
        before += literals(old.stdout)
    try:
        after += literals(open(f'{TREE}/{path}').read())
    except FileNotFoundError:
        pass
print(f'files {len(files)}, literals before {sum(before.values())}, after {sum(after.values())}')
print('only before:', sorted((before - after).elements()))
print('only after:', sorted((after - before).elements()))

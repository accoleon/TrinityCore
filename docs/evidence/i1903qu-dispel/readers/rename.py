#!/usr/bin/env python3
"""rename.py SET.stage OLD NEW > set.stage: the same parties with the letter before each name's last one changed from OLD to NEW."""
import re, sys
text = open(sys.argv[1]).read()
for name in sorted(set(re.findall(r'^bot (\S+)', text, re.M))):
    assert name[-2] == sys.argv[2], name
    text = re.sub(r'\b' + name + r'\b', name[:-2] + sys.argv[3] + name[-1], text)
sys.stdout.write(text)

#!/usr/bin/env python3
"""Strikes of the spells whose script picks the targets: on a Magma or Volatile Totem, on others while one is struck or strikes in the same instance, on others else. FILE"""
import sqlite3,sys,collections as C
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
U={u for u,in d.execute('select id from unit where entry in (248666,272074)')}; S={}
for q in ('select instance_id,target,t from damage_done where target in (select id from unit where entry in (248666,272074))','select instance_id,source,t from damage_taken where spell in (1246825,1309931)'):
    for i,u,t in d.execute(q): a=S.setdefault((i,u),[t,t]); a[0]=min(a[0],t); a[1]=max(a[1],t)
R=C.defaultdict(lambda:[0,0,0])
for i,sp,u,t in d.execute('select instance_id,spell,target,t from damage_done where spell in (459497,1286970,433808,188443)'):
    R[sp][0 if u in U else 1 if any(k[0]==i and a<=t<=b for k,(a,b) in S.items()) else 2]+=1
print({459497:'Nimble Flurry',1286970:'Rune of Unleashed Fire',433808:'Divine Guidance',188443:'Chain Lightning'}); print('spell: [on a totem, on others while one stands, on others else]',dict(R))

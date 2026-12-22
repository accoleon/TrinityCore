"""mktab.py: the four guide tables; run from the tree root with sp.py's client data, the tip's sources and the world database's spell_script_names."""
import sys; sys.argv=['x']
exec(open('/tmp/i1903kj/gt2.py').read().split("if __name__=='__main__'")[0])
R=T+'../tip-src/'
SS=collections.defaultdict(set)
for l in open('/tmp/i1903kj/ssn.tsv'):
    p=l.rstrip('\n').split('\t')
    if p[0].isdigit(): SS[int(p[0])].add(p[1])
for k,v in S.items(): SS[k]|=v
jk=open(T+'docs/evidence/i1903jk/table.md').read().split('\n')
def jkres(i):
    for l in jk:
        if re.match(rf'\| [^|]*\b{i} \|',l): return l.rstrip(' |').split('|')[-1].strip()
sn={r['_id']:r for r in d['SpellName']}
def nm(i,g):
    m=re.search(rf'<spell {i} ([^>]+)>',g); return m[1] if m else name(i)
def loc(c): return f"`{c}` {cls[c][0].split('/')[-1]}:{cls[c][1]}" if c in cls else f"`{c}`"
C={16196:('wrong, corrected','refunded 1 / 0.6 / 0.25 %; now 0.8 / 0.48 / 0.2 %'),382039:('missing, added','the consumed Riptide; the extra bounce worked from data'),
462486:('missing, added','grant, button 462603, heal 207778'),462488:('missing, added','button override; stacks and duration from data'),
73685:('partly missing, added','its heal and buff worked; the Ancestor it calls did not exist for Restoration'),443454:('works by script','8 s Ancestor in the log'),
447415:('missing, added','Riptide, Unleash Life'),1223391:('missing, added','Healing Wave'),447433:('missing, added','Chain Heal, Healing Rain, Healing Stream, Stormstream, Healing Tide'),
462443:('works from data','a proc of Deeply Rooted Elements lasts 6.0 s in the log with the talent, as ours'),1253093:('works from data','aura 108'),1267093:('works from data','30 % in the client data (the guide says 40 %)'),
447419:('works by script','Flame Shock, Lightning Bolt, Lava Burst'),447425:('works by script','Chain Lightning'),382194:('works by script','read in `spell_sha_mastery_deep_healing`'),
429634:('wrong, corrected','any melee ability granted a stack; now Mortal Strike, Shield Slam, Cleave and Revenge on three targets'),436358:('missing, added','the channel had no strike'),
280776:('works by script','the Fury id; Arms uses 29725 / 52437, `spell_warr_sudden_death_spent`'),280721:('works by script','the Fury id; Arms uses 29725 / 52437'),228920:('works from data','summon and 156287; not staged'),
315508:('works by script','the old id; the button is 1214909, `spell_rog_roll_the_bones_sets`'),
449537:('missing, added','449538 was never granted'),1244258:('wrong, reported','1244393 has no end: the 2 s after energy rises above 30 % never run out; 0 of 9 logged Ferals take it')}
SENT={'Restoration-Shaman':[
('Earth Shield, Deluge, mastery and crit raise each Chain Heal jump on its own','works by script','spell_sha_deluge'),('Unleash Life and Flow of the Tides are fixed as the jumps begin, for the whole Chain Heal','missing for Flow of the Tides, added','spell_sha_chain_heal_flow_of_the_tides'),
('each jump heals 30 % less; Ascendance adds three jumps at 10 % less','works from data',''),('Chain Heal picks the most injured','works by core; a jump can land on a pet, an Ancestor or a guardian (open)',''),
('Ascendance: Healing Wave always crits and also heals a nearby ally for half, as a cast of its own','works by script','spell_sha_healing_wave'),('Lively Totems: free Chain Heal with Healing Stream, Healing Tide and Spirit Link Totem','works by script','spell_sha_restoration_totem_summon'),
('Deeply Rooted Elements rolls on every applied Riptide, Primal Tide Core\'s too','works by script','spell_sha_deeply_rooted_elements'),('Preeminence helps a proc','its haste does; the longer duration does not, in the log either',''),
('Swiftness grants a Stormstream Totem, and its cooldown starts when the buff is spent','works by script','spell_sha_swiftness_stormstream'),('Stormstream Totem spends no Healing Stream charge','works by script','spell_sha_stormstream_totem'),
('Ancestral Swiftness calls an Ancestor only with Nature\'s Swiftness known','works by script','spell_sha_ancestral_swiftness_ancestor'),('an Ancestor copies the shaman\'s heals and damage spells','heals missing, added','spell_sha_ancestors_heal'),
('a Healing Rain or Surging Totem gives a Downpour','missing, added','spell_sha_downpour_talent')],
'Arms-Warrior':[('Colossal Might holds ten stacks with Dominance of the Colossus','works from data (429636 effect 0)',''),('Mortal Strike no longer shortens Demolish','works: nothing in the tree does',''),
('Demolish profits from the stacks held','missing (no strike), added','spell_warr_demolish'),('Sweeping Strikes cleaves single target abilities','works by script','spell_warr_sweeping_strikes_hit'),
('Cleave applies and refreshes Rend','works by script','spell_warr_rend_bleed'),('Anger Management shortens Colossus Smash','works by script (earlier audit)',''),('Bladestorm triggers Unhinged and Violent Euphoria','works by script','spell_warr_bladestorm_unhinged')],
'Feral-Druid':[('Berserk: a combo point every 1.5 s, one more per generator, a buffer past five','works by script','spell_dru_berserk_combo_generator'),('Coiled to Spring needs a point past the buffer too','missing, added','spell_dru_overflowing_power_store'),
('Rake, Rip and Moonfire keep the strength they were cast with','works by script','spell_dru_tigers_fury_bleed_snapshot'),('Moonfire in Cat Form with Lunar Inspiration','works by script','spell_dru_lunar_inspiration'),
('Apex Predator\'s Craving gives a free, full Ferocious Bite','works by script','spell_dru_apex_predators_craving'),('Chomp is usable below 30 % energy and 2 s after','wrong, reported','')],
'Outlaw-Rogue':[('Adrenaline Rush: energy regeneration and a shorter global cooldown','works from data and script','spell_rog_adrenaline_rush'),('Restless Blades shortens cooldowns by combo points spent','works by script (earlier audit)',''),
('Opportunity stacks to six and raises Pistol Shot','works by script','spell_rog_opportunity_buff'),('Ace Up Your Sleeve returns combo points after Between the Eyes','works by script (earlier audit)',''),
('Roll the Bones in stages, each adding one bonus','works by script (button 1214909; 315508 is the old id)','spell_rog_roll_the_bones_sets'),('Preparation resets five cooldowns','works by script','spell_rog_preparation')]}
out=sys.stdout; tot=collections.Counter()
for g in SENT:
    txt=open(G+g+'.txt').read(); rows=[]
    for i in guide(g):
        sc=sorted(x for x in SS.get(i,[]) if x.startswith('spell_')); j=jkres(i)
        if i in C: v,h=C[i]
        elif sc: v,h='works by script',''
        elif j: v,h='works'+(' from data' if not idline.get(i) else ' by script'),f'earlier audit: {j}'
        elif idline.get(i): v,h='works by script',''
        else: v,h='works from data',''
        w='; '.join(loc(x) for x in sc[:3]) or '; '.join(f"{a.split('/')[-1]}:{b}" for a,b in idline.get(i,[])[:1])
        if j and 'earlier' not in h: h=(h+'; ' if h else '')+f'earlier audit: {j}'
        rows.append((f'{nm(i,txt)} {i}',v,w,h))
    c=collections.Counter(('missing' if 'missing' in v else 'wrong' if 'wrong' in v else 'by script' if 'script' in v else 'from data') for _,v,_,_ in rows)
    tot[g]=c; print(f'\n## {g}: {len(rows)} spells, {len(SENT[g])} mechanic sentences\n\nSpells: '+', '.join(f'{k} {v}' for k,v in sorted(c.items()))+'\n\n| spell | verdict | where | note |\n|---|---|---|---|')
    for r in rows: print('| '+' | '.join(r)+' |')
    print('\n| mechanic, in our words | verdict | where |\n|---|---|---|')
    for a,v,w in SENT[g]: print(f'| {a} | {v} | {loc(w) if w else ""} |')

import re,sys,collections
stacks=[];cur=None
for line in open(sys.argv[1],errors='replace'):
    if not line.strip():
        if cur is not None: stacks.append(cur); cur=None
        continue
    if not line.startswith((' ','\t')): cur=[]; continue
    p=line.strip().split(None,1); s=p[1] if len(p)>1 else '?'
    if cur is not None: cur.append(s)
N=len(stacks)
groups=[
 ('broadcast delivery (SendMessageToSet*/combat log visit)', r'MessageDistDeliverer<|WorldObject::SendMessageToSet|Player::SendMessageToSet|SendCombatLogMessage'),
 ('MonsterMove build in Launch', r'MonsterMove::Write|MonsterMove::InitializeSplineData'),
 ('Map::SendObjectUpdates', r'Map::SendObjectUpdates'),
 ('visibility of non-units', r'UpdateVisibilityOf<(AreaTrigger|GameObject|DynamicObject|Corpse|SceneObject|Conversation)>'),
 ('create/destroy blocks + initial packets for units', r'BuildCreateUpdateBlockForPlayer|SendUpdateToPlayer|SendInitialVisiblePackets|SendOutOfRangeForPlayer|BuildOutOfRangeUpdateBlock'),
 ('quest giver status / interactions', r'UpdateVisibleObjectInteractions|SendQuestGiverStatusMultiple'),
]
kept=[('unit visibility CanSeeOrDetect (kept)', r'Player::UpdateVisibilityOf(?!<(AreaTrigger|GameObject))'),
 ('creature aggro LOS: CanSeeOrDetect directly under Cell::VisitCircle (kept)', None)]
tot=0; anyc=0
for name,rx in groups:
    r=re.compile(rx); c=sum(1 for st in stacks if any(r.search(f) for f in st)); print(f'{100*c/N:5.2f}%  {name}')
allr=re.compile('|'.join(rx for _,rx in groups))
u=sum(1 for st in stacks if any(allr.search(f) for f in st))
print(f'{100*u/N:5.2f}%  UNION skippable (upper bound: all receivers clientless, no client on map)')
r=re.compile(r'Player::UpdateVisibilityOf'); nu=re.compile(r'UpdateVisibilityOf<(AreaTrigger|GameObject|DynamicObject|Corpse|SceneObject|Conversation)>|BuildCreateUpdateBlockForPlayer|SendUpdateToPlayer|SendInitialVisiblePackets')
c=sum(1 for st in stacks if any(r.search(f) for f in st) and not any(nu.search(f) for f in st)); print(f'{100*c/N:5.2f}%  unit visibility set maintenance (kept: pet unsummon, vehicle accessory detection)')
c=0
for st in stacks:
    for i,f in enumerate(st):
        if 'WorldObject::CanSeeOrDetect' in f:
            if i+1<len(st) and 'Cell::VisitCircle' in st[i+1]: c+=1
            break
print(f'{100*c/N:5.2f}%  creature-side CanSeeOrDetect in relocation (CreatureUnitRelocationWorker -> MoveInLineOfSight, kept)')

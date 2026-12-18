import re,sys
G='g'; OUT=sys.argv[1]
orig=open('orig.cpp').read().split('\n')
lic='\n'.join(orig[:16])+'\n'
inc=[l for l in orig[20:75] if l.startswith('#include')]
macro_comment='\n'.join(orig[76:81])+'\n'
macros='\n'.join(orig[81:87])+'\n'
desc={
'BotRotationMgrTick':'BotRotationMgr: UpdateBot (the per-tick rotation entry) and the encounter tactic orders it runs.',
'BotRotationMgrHealProject':'BotRotationMgr: the incoming-damage prediction (predicted enemy casts, hit estimates) and the projected health of a member.',
'BotRotationMgrTimelineBuild':'BotRotationMgr: building the party timeline (scripted enemy casts, heal effects, kick danger and control names).',
'BotRotationMgrHealSwap':'BotRotationMgr: heal target resolution, the next heal of a rotation, peel heals in flight and the heal swap.',
'BotRotationMgrResurrect':'BotRotationMgr: resurrect reach, the resurrection spells a bot knows and TryResurrectPartyMember.',
'BotRotationMgrTargets':'BotRotationMgr: where a rotation row gets its target (UnitFor, sets, enemy counts, nearby enemies and attackers).',
'BotRotationMgrCastVerify':'BotRotationMgr: cast verification, the observed cancels, misses and heals, and recent damage.',
'BotRotationMgrDsl':'BotRotationMgr: the rotation DSL walk (RunDslRotation), derived spells and the conjure log.',
'BotRotationMgrTimeline':'BotRotationMgr: the consumers of the party timeline (view, deadly count, external and defensive casts, kick assignment verdicts).',
'BotRotationMgrKick':'BotRotationMgr: the party kick pass, kick assignments, kick orders and their outcomes.',
}
for p,d in desc.items():
    body=open(f'{G}/{p}.body').read()
    uses=re.search(r'BOT_ROTATION_(SITE|STR)',body)
    out=lic+'// '+d+'\n\n'+'\n'.join(inc)+'\n\n'
    if uses: out+=macro_comment+macros+'\n'
    out+='#include "BotRotationMgrInternal.h"\n\nusing namespace BotRotationDetail;\n\n'+body
    open(f'{OUT}/{p}.cpp','w').write(out)

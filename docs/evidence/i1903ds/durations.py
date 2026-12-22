"""Rip from a 5-point Primal Wrath and the Frantic Frenzy bleed: the core's integer arithmetic before and after, against the reference's
last tick after a fresh application (refpw.py: 9.60 s; the archive's 7.43-7.52 s, dur2.py)."""
CP=5; EFFECT1=2.0*0.8            # Primal Wrath effect 1 after Circle of Life and Death (seconds)
RIP_BASE=4000*(1+CP)             # CalcSpellDuration: no spell modifiers
rip_mod=int(RIP_BASE*0.8)        # Aura::CalcMaxDuration: with them
want=int(EFFECT1*1000)*(1+CP)
for name,div in (("before",RIP_BASE),("after",rip_mod)):
    pct=100.0*want/div
    print(f"Primal Wrath Rip {name}: scale {pct:.1f}% of {rip_mod} ms = {int(rip_mod*pct/100)} ms; refreshed inside the pandemic window at most {int(rip_mod*pct/100*1.3)} ms")
def run(period,strikes,new):
    """bleed ticks after five strikes 200 ms apart; the bleed's 4800 ms base duration"""
    timer=0;done=0;ticks=[];dur=mx=0;t=0;alive=False
    for step in range(0,12000,50):
        if step in strikes:
            if not alive: alive=True;timer=0;dur=mx=4800
            elif new: mx=4800+period; dur=4800+period-timer
            else: dur=mx=4800
            done=0
        if not alive: continue
        dur-=50; timer+=50
        if timer>=period:
            timer-=period
            if done+1<=mx//period and dur>=0: done+=1; ticks.append(step+50)
        if dur<=0: break
    return ticks
S={0,200,400,600,800}
for p in (2000,1600,1400,1250,1100):
    a,b=run(p,S,False),run(p,S,True)
    print(f"Frantic Frenzy period {p} ms: before {len(a)} ticks, last {a[-1]-800} ms after the last strike; after {len(b)} ticks, last {b[-1]-800} ms")

import sys
p=sys.argv[1]
s=open(p).read()
def cut(old):
    global s
    assert s.count(old)==1,old[:60]
    s=s.replace(old,'')
wv_old='''#
#    Bot.Steer.WalkValidator
#        Description: The server-side walk validator for bot spline legs (BotWalkValidator).
#                     A ground leg is walked from the bot's position in sampled steps with
#                     the player client's ground rules (step-up 1.0 yd, 50 deg slope, the
#                     step-down probe, the leg's z on the walked ground, knee/head rays)
#                     before it launches; a refused leg is a blocked bearing. Flying,
#                     swimming, transport and vehicle legs are not judged. Read per leg.
#        Default:     2 - (Enforce: a refused leg never launches)
#                     1 - (Log only: Travel.steer.walk_reject events, the leg still launches)
#                     0 - (Disabled)

Bot.Steer.WalkValidator = 2

'''
cut(wv_old)
cut('''Bot.Dungeon.NavLink.Enabled = 1
Bot.Dungeon.NavLink.CooldownSeconds = 15
''')
for a,b in [('#    Bot.Travel.Enabled\n','#    Bot.Travel.Executor.Enabled\n'),('Bot.Travel.Enabled = 1\n','Bot.Travel.Executor.Enabled = 1\n'),
            ('#     Bot.Travel.Fly.Enable\n','#     Bot.Travel.Flight.Enabled\n'),('Bot.Travel.Fly.Enable = 1\n','Bot.Travel.Flight.Enabled = 1\n'),
            ('#     Bot.Travel.Fly.MinDistance\n','#     Bot.Travel.Flight.MinDistance\n'),('Bot.Travel.Fly.MinDistance = 150\n','Bot.Travel.Flight.MinDistance = 150\n'),
            ('#     Bot.Travel.Fly.Speed\n','#     Bot.Travel.Flight.Speed\n'),('Bot.Travel.Fly.Speed = 65\n','Bot.Travel.Flight.Speed = 65\n')]:
    assert s.count(a)==1,a
    s=s.replace(a,b)
anchor='Bot.Travel.Flight.Speed = 65\n'
s=s.replace(anchor,anchor+'''
'''+wv_old.replace('Bot.Steer.WalkValidator','Bot.Travel.Executor.WalkValidator').rstrip('\n')+'''

#
#    Bot.Travel.NavLink.Enabled
#        Description: Cross a dungeon's off-mesh navigation link (a jump-down, a drop, a
#                     ledge the navmesh does not connect) during a dungeon run's march: the
#                     bot takes the link's far mouth when the march is blocked (item 367).
#                     0 skips every probe and the march walks the navmesh only.
#        Default:     1 - (Enabled)

Bot.Travel.NavLink.Enabled = 1

#
#    Bot.Travel.NavLink.CooldownSeconds
#        Description: Seconds before the same navigation link may be crossed again by the
#                     same bot (a link that did not get it anywhere is not retried at once).
#        Default:     15

Bot.Travel.NavLink.CooldownSeconds = 15
''',1)
open(p,'w').write(s)

# Way of the Crane aura probe (binary a1ec34304a plus temporary probes, not committed)

Probe raid `probe.stage` (vNkXcCVTYx2p8BZD#1, suffix px). Server.log of that boot (overwritten by the next boot; lines copied verbatim):

    INFO WOTCPROBE AddSpell Theizakpx castSpell true inWorld true loading false hasAuraBefore false
    INFO WOTCPROBE AddSpell Theizakpx hasAuraAfter true
    INFO WOTCPROBE RemoveOwnedAura Theizakpx mode 2
    DEBUGPlayer Theizakpx is being teleported in to map 3004 (x: -45, y: 0, z: 557.83) Result: 0

Mode 2 is AURA_REMOVE_BY_INTERRUPT. SpellInterrupts of 388779: AuraInterruptFlags[0] 0x480000 (LeaveWorld 0x80000 |
EnterWorld 0x400000), AuraInterruptFlags[1] 0x4040 (ChangeSpec | ChangeTalent). The talent's passive aura is cast when the trait
learns it and removed by the far teleport into the raid finder instance; the spell stays learned (`.bots knows` HasSpell 1) and
nothing casts it again, so spell_monk_way_of_the_crane_spinning_crane_kick (Load: HasAura 388779) never ran. Wave after2 logged
`Way of the Crane 388779 of Theizakdx: known, aura missing at Spinning Crane Kick 107270`.

Of the staged Mistweaver's 80 trait spells, two carry LeaveWorld: 388779 and Paralysis 115078 (an active spell).

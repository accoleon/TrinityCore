-- Mystic Touch 8647: each monk hit that deals damage applies Mystic Touch 113746 (Physical damage taken +5%) to its target.
-- Counterstrike 383800: Tiger Palm spends the charge; effect 1's trigger spell field (Spinning Crane Kick 101546) is not cast on
-- proc; the Brewmaster channel 322729 spends it and its 107270 pulses deal effect 1 percent more.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_mystic_touch', 'spell_monk_counterstrike',
    'spell_monk_counterstrike_spinning_crane_kick', 'spell_monk_counterstrike_spinning_crane_kick_damage');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(8647, 'spell_monk_mystic_touch'),
(383800, 'spell_monk_counterstrike'),
(322729, 'spell_monk_counterstrike_spinning_crane_kick'),
(107270, 'spell_monk_counterstrike_spinning_crane_kick_damage');

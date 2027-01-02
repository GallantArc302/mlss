@ Songs and sound effects for the sound driver.
@
@ A sequence starts with the channels it uses and the offset of the track of every channel. Channels
@ 0-7 play samples, channels 8-11 are the PSG channels (square 1, square 2, wave and noise).
@ All lengths are in ticks, with 48 ticks in a quarter note.
@
@ The driver also has commands for detune, vibrato, tremolo and nested loops, and notes with a gap
@ after them, but no sequence uses them.

	@ Keys: Cn4 is middle C, Cs4 the C sharp above it. The lowest octave is M1 (-1).
	.macro define_octave octave:req, base:req
	.equiv Cn\octave, \base + 0
	.equiv Cs\octave, \base + 1
	.equiv Dn\octave, \base + 2
	.equiv Ds\octave, \base + 3
	.equiv En\octave, \base + 4
	.equiv Fn\octave, \base + 5
	.equiv Fs\octave, \base + 6
	.equiv Gn\octave, \base + 7
	.equiv Gs\octave, \base + 8
	.equiv An\octave, \base + 9
	.equiv As\octave, \base + 10
	.equiv Bn\octave, \base + 11
	.endm

	define_octave M1, 0
	define_octave 0, 12
	define_octave 1, 24
	define_octave 2, 36
	define_octave 3, 48
	define_octave 4, 60
	define_octave 5, 72
	define_octave 6, 84
	define_octave 7, 96
	define_octave 8, 108
	.equiv Cn9, 120
	.equiv Cs9, 121
	.equiv Dn9, 122
	.equiv Ds9, 123
	.equiv En9, 124
	.equiv Fn9, 125
	.equiv Fs9, 126
	.equiv Gn9, 127

	@ Starts a sequence with the channels it uses, in ascending order. One track_offset for every
	@ channel has to follow.
	.macro sequence name:req, channels:vararg
	.align 2, 0
	.global \name
\name:
	.set __sequence__, \name
	.set __channels__, 0
	.ifnb \channels
	.irp channel, \channels
	.set __channels__, __channels__ | (1 << \channel)
	.endr
	.endif
	.2byte __channels__
	.endm

	.macro track_offset track:req
	.2byte \track - __sequence__
	.endm

	@ Plays a note.
	.macro note key:req, length:req
	.if (\length) < 1 || (\length) > 0xDF
	.error "the length of a note has to be 1-223"
	.endif
	.byte \length, \key
	.endm

	@ Plays a note without ending it: the next note only changes the pitch. Without a length, the next
	@ command follows immediately.
	.macro tie key:req, length
	.ifb \length
	.byte 0x00, \key
	.else
	.byte 0x00, (\key) | 0x80, \length
	.endif
	.endm

	.macro vibrato intensity:req, length:req, delay:req
	.byte 0xE0, \intensity, \length, \delay
	.endm
	
	.macro vibrato_enable
	.byte 0xE1
	.endm

	.macro vibrato_disable
	.byte 0xE2
	.endm

	.macro tremolo intensity:req, length:req, delay:req
	.byte 0xE3, \intensity, \length, \delay
	.endm
	
	.macro tremolo_enable
	.byte 0xE4
	.endm

	.macro tremolo_disable
	.byte 0xE5
	.endm

	.macro instrument index:req
	.byte 0xF0, \index
	.endm

	@ 0-255
	.macro volume value:req
	.byte 0xF1, \value
	.endm

	@ 0 (right) to 255 (left), 127 and 128 are the center. PSG channels only have right, center and left.
	.macro pan value:req
	.byte 0xF2, \value
	.endm

	@ Range of pitch_bend: in semitones for the sample channels, in half semitones for the PSG channels
	.macro bend_range value:req
	.byte 0xF4, \value
	.endm

	@ -128 to 127
	.macro pitch_bend value:req
	.byte 0xF5, \value
	.endm

	.macro rest length:req
	.byte 0xF6, \length
	.endm

	.macro jump target:req
	.byte 0xF8
	.2byte \target - (. + 2)
	.endm

	@ Beats per minute. Every track has its own tempo.
	.macro tempo value:req
	.byte 0xF9, \value
	.endm

	.macro end_track
	.byte 0xFF
	.endm

@ Instruments are lists of key zones. The zone with the played key has the sound and its envelope:
@   sound    index of the sample, duty cycle of the square channels (0-3) or index of the pattern of the
@            wave channel; not used by the noise channel
@   attack   speed from silence to the full volume, 255 is immediate
@   decay    speed from the full volume to the sustain level. The sample channels don't use it: the
@            mixer always goes to the sustain level at once.
@   sustain  volume while the note is held, 255 is the full volume
@   release  speed from the sustain level to silence when the note ends, 255 is immediate
@ The square and noise channels only use the upper 3 bits of the speeds, and never leave the full volume
@ if the decay is 224 or higher. The wave channel has no envelope, it always plays at the full volume.
@ Keys without a zone are silent.

	@ Entry of the offset table at the start of dInstruments
	.macro instrument_offset label:req
	.2byte \label - dInstruments
	.endm

	.macro key_zone low:req, high:req, sound:req, attack:req, decay:req, sustain:req, release:req
	.byte \low, \high
	.2byte \sound
	.byte \attack, \decay, \sustain, \release
	.endm

	.macro all_keys sound:req, attack:req, decay:req, sustain:req, release:req
	key_zone CnM1, Gn9, \sound, \attack, \decay, \sustain, \release
	.endm

	@ Plays a sample at its own pitch instead of the pitch of the key.
	.macro drum key:req, sample:req, attack:req, decay:req, sustain:req, release:req
	key_zone \key, \key, (\sample) | 0x8000, \attack, \decay, \sustain, \release
	.endm



@ Sample Names
	.equiv smpl_celesta, 0
	.equiv smpl_piano, 1
	.equiv smpl_vibraslap, 2
	.equiv smpl_rotaryorgan, 3
	.equiv smpl_synthbass, 4
	.equiv smpl_kick, 5
	.equiv smpl_snare, 6
	.equiv smpl_clarinet, 7
	.equiv smpl_guitar, 8
	.equiv smpl_panflute, 9
	.equiv smpl_vibraphone, 10
	.equiv smpl_synthbass_2, 11 @ duplicate
	.equiv smpl_flute_low, 12
	.equiv smpl_flute_high, 13
	.equiv smpl_marimba, 14
	.equiv smpl_frenchhorn, 15
	.equiv smpl_deepsynthbass, 16
	.equiv smpl_steeldrum, 17
	.equiv smpl_brass, 18
	.equiv smpl_saxophone, 19
	.equiv smpl_saxensemble, 20
	.equiv smpl_organ, 21
	.equiv smpl_synthpluck, 22
	.equiv smpl_strings_high, 23
	.equiv smpl_timpani, 24
	.equiv smpl_sitar, 25
	.equiv smpl_hornensemble, 26
	.equiv smpl_accordion, 27
	.equiv smpl_tuba, 28
	.equiv smpl_pizzicato, 29
	.equiv smpl_pizzicato_octave, 30
	.equiv smpl_harpsichord, 31
	.equiv smpl_strings_low, 32
	.equiv smpl_cheer, 33
	.equiv smpl_guitarcut, 34
	.equiv smpl_tom_high, 35
	.equiv smpl_tom_low, 36
	.equiv smpl_flute, 37
	.equiv smpl_eruption, 38
	.equiv smpl_pickedbass, 39
	.equiv smpl_motor, 40
	.equiv smpl_combo_great, 41
	.equiv smpl_combo_fail, 42
	.equiv smpl_combo_hurt, 43
	.equiv smpl_combo_ok, 44
	.equiv smpl_lm_vacuum, 45
	.equiv smpl_yoshi_swallow, 46
	.equiv smpl_yoshi_pop, 47
	.equiv smpl_lm_pause, 48
	.equiv smpl_lm_ghost, 49
	.equiv smpl_spinjump, 50
	.equiv smpl_powerup, 51
	.equiv smpl_mario_luigi1, 52
	.equiv smpl_mario_luigi2, 53
	.equiv smpl_mario_mammamia1, 54
	.equiv smpl_mario_mammamia2, 55
	.equiv smpl_mario_yah, 56
	.equiv smpl_mario_wahaa, 57
	.equiv smpl_mario_yippee, 58 @ Unused, prototype spin sound
	.equiv smpl_mario_letsgo1, 59
	.equiv smpl_mario_letsgo2, 60
	.equiv smpl_mario_wah, 61
	.equiv smpl_mario_hoho, 62
	.equiv smpl_mario_fire, 63 @ Tickle in prototype
	.equiv smpl_mario_jump, 64
	.equiv smpl_mario_spin, 65
	.equiv smpl_mario_hammer, 66
	.equiv smpl_mario_mallet, 67 @ Removed, prototype only
	.equiv smpl_mario_laugh1, 68
	.equiv smpl_mario_laugh2, 69
	.equiv smpl_mario_laugh3, 70
	.equiv smpl_mario_laugh4, 71 @ Removed, prototype only
	.equiv smpl_luigi_mario1, 72
	.equiv smpl_luigi_mario2, 73
	.equiv smpl_luigi_mammamia, 74
	.equiv smpl_luigi_yuh, 75
	.equiv smpl_luigi_yah, 76
	.equiv smpl_luigi_yahoo, 77
	.equiv smpl_luigi_okay1, 78 @ Unused
	.equiv smpl_luigi_okiedokie, 79
	.equiv smpl_luigi_ochikochi, 80
	.equiv smpl_luigi_thunder, 81 @ Tickle in prototype
	.equiv smpl_luigi_jump, 82
	.equiv smpl_luigi_high, 83
	.equiv smpl_luigi_hammer, 84
	.equiv smpl_luigi_mallet, 85 @ Removed, prototype only
	.equiv smpl_luigi_ohyeah1, 86
	.equiv smpl_luigi_hah, 87
	.equiv smpl_luigi_laugh1, 88
	.equiv smpl_luigi_laugh2, 89
	.equiv smpl_luigi_laugh3, 90
	.equiv smpl_luigi_laugh4, 91 @ Removed, prototype only
	.equiv smpl_luigi_laugh5, 92 @ Removed, prototype only
	.equiv smpl_jump, 93
	.equiv smpl_roar, 94
	.equiv smpl_firework, 95
	.equiv smpl_fireworkfizzle, 96
	.equiv smpl_woosh, 97
	.equiv smpl_thunder, 98
	.equiv smpl_explosion1, 99

@ Instrument Names
	.equiv inst_percussion, 0
	.equiv inst_piano, 1
	.equiv inst_rotaryorgan, 2
	.equiv inst_synthbass, 3
	.equiv inst_wave4, 3 @ Wave
	.equiv inst_kicksnare, 4 @ Unused
	.equiv inst_celesta, 5
	.equiv inst_frenchhorn, 6
	.equiv inst_electricpercussion, 7
	.equiv inst_saxophone, 8
	.equiv inst_saxensemble, 9
	.equiv inst_organ, 10
	.equiv inst_synthpluck, 11
	.equiv inst_marimba, 12
	.equiv inst_brass, 13
	.equiv inst_steeldrum, 14
	.equiv inst_strings_soft, 15
	.equiv inst_timpani, 16
	.equiv inst_sitar, 17
	.equiv inst_hornensemble, 18
	.equiv inst_clarinet, 19
	.equiv inst_guitar, 20
	.equiv inst_panflute, 21
	.equiv inst_accordion, 22
	.equiv inst_tuba, 23
	.equiv inst_pizzicato, 24
	.equiv inst_octavepizzicato, 25
	.equiv inst_harpsichord, 26
	.equiv inst_choir, 27
	.equiv inst_orchestrahit, 28
	.equiv inst_mutedtrumpet, 29
	.equiv inst_churchorgan, 30
	.equiv inst_guitarcut, 31
	.equiv inst_flute1, 32
	.equiv inst_pickedbass, 33
	.equiv inst_guitar_softer, 34
	.equiv inst_organ_soft, 35
	.equiv inst_organ_softest, 36
	@ No 37
	.equiv inst_deepsynthbass, 38
	.equiv inst_synthbass_plucked, 39
	@ No 40-48
	.equiv inst_strings, 49
	.equiv inst_deepstrings, 50
	.equiv inst_deepstrings_soft, 51
	@ No 52-72

@ Song Names
	.equiv song_none, 0
	.equiv song_unused_placeholder, 1
	.equiv song_battle_unused, 2
	.equiv song_minigame, 3
	.equiv song_borderjump, 4
	.equiv song_starstachesmash, 5
	.equiv song_unused_tomatoadventure1, 6
	.equiv song_unused_tomatoadventure2, 7
	.equiv song_stardustfields, 8
	.equiv song_hoohoomountain, 9
	.equiv song_battle, 10
	.equiv song_battlewin, 11
	.equiv song_beanbeanfields, 12
	.equiv song_chucklehuckwoods, 13
	.equiv song_seabed, 14
	.equiv song_beanbeancastle, 15
	.equiv song_battleboss, 16
	.equiv song_woohoohooniversity, 17
	.equiv song_teeheevalley, 18
	.equiv song_jokesend, 19
	.equiv song_littlefungitown, 20
	.equiv song_ohooasis, 21
	.equiv song_underground, 22
	.equiv song_peachscastle, 23
	.equiv song_bowserscastle, 24
	.equiv song_marioshouse, 25
	.equiv song_specialitem, 26
	.equiv song_intro, 27
	.equiv song_princepeasley, 28
	.equiv song_cackletta, 29
	.equiv song_fileselect, 30
	.equiv song_hoohoovillage, 31
	.equiv song_devistation, 32
	.equiv song_fawful, 33
	.equiv song_koopacruiser, 34
	.equiv song_danger, 35
	.equiv song_popple, 36
	.equiv song_cacklettaboss, 37
	.equiv song_bowletta, 38
	.equiv song_ending, 39
	.equiv song_credits, 40
	.equiv song_title, 41
	.equiv song_chateaudechucklehuck, 42
	.equiv song_woohoohooniversity_unused, 43
	.equiv song_cacklettafinal, 44
	.equiv song_teeheevalley_unused, 45
	.equiv song_hoohoovillage_unused, 46
	.equiv song_fileselect_unused, 47
	.equiv song_egadd, 48
	.equiv song_luigismansion, 49
	.equiv song_win, 50
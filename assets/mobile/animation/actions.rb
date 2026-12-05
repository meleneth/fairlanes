# frozen_string_literal: true

# Skeletal intent is independent of the decal archetype. Squish is a body
# attack, while Frost Fan and Laser Sweep have spell and ranged releases.
skill_motion :attack, %i[thump eviscerate bump squish smack thump_around rake_line smackdown_sweep bumper_rush bite claw]
skill_motion :cast, %i[poison cold_snap flame_strike flame_wave joltspasm rocks_fall sour_breath
                       blood_bloom ice_splitter gravity_sigh kindle_wound frost_fan whiteout forked_jolt
                       static_field hush_hex miasma_cloud rot_bloom root_leech cave_in weight_of_tuesday
                       smoke_screen signal_jam blue_screen null_pointer event_horizon web_snare
                       gnat_cloud signal_flare starblaze cinderburst visitor_fall pack_howl]
skill_motion :ranged, %i[pebble_spit snap_shot burst_fire suppressing_fire laser_stitch laser_sweep
                         packet_storm venom_needle grenade_lob plasma_arc]
skill_motion :guard, %i[brace shell_guard armor_plate rime_armor cinder_veil battle_focus burrow]
skill_motion :support, %i[mercyburst mercywave clearbell choirguard field_dressing reboot_pulse
                          clock_up overcharge checksum_ward]
skill_motion :flee, %i[flee]
skill_motion :observe, %i[observe]

# These motions depend on the acting anatomy or available prop.
monster_motion %i[grass_wolf moss_wolf], %i[claw], :quadruped_claw
monster_motion %i[tarantula_nomad], %i[bite], :spider_tarantula_pounce
monster_motion %i[tarantula_nomad holo_tarantula webling_spider], %i[web_snare], :spider_web
monster_motion %i[dust_hare], %i[gnat_cloud], :hare_dust_kick
monster_motion %i[fire_drake], %i[flame_wave], :drake_cast
monster_motion %i[grenadier_badger], %i[grenade_lob], :badger_lob
monster_motion %i[powder_rat], %i[grenade_lob], :mouse_lob
monster_motion %i[pickaxe_goblin], %i[smackdown_sweep], :upright_attack

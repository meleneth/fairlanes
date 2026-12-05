# Skeletal animation coverage

The baseline had two families and ten clips. Chibi and its two modular part sets used humanoid. Grass Wolf, Moss Wolf and Trench Wolf used quadruped. Other creature models used the legacy transform timeline.

The matrix follows declared biome plans. Woodland floor overrides also use Antler Stag, and Plains shares the Field Mouse. The Visitor raid and unassigned content are included.

The sweep covers 72 creature kinds, the playable chibi and its two modular part
sets, and the training dummy. The generated archive contains 34 rigs and 346
clips. The generated action table checks all 72 skill definitions against the
hero rig and 327 creature/skill pairs, including the selector's Observe and
Thump alternatives.

Every actor rig has a primary idle, an alternate idle, a physical action,
a cast, a masked hit reaction, an evasion reaction, and a death pose. The
[skill routing catalog](../assets/mobile/animation/actions.rb) assigns ranged,
defensive, healing, support, flee, and creature-specific moves. Heroes also
have blade, axe, staff, bow, and unarmed choices, revival, victory, and level-up.

| Origin biome | Motion signatures |
| --- | --- |
| Woodland | Mouse and hare spring from their hind legs, badger winds up low, gel squashes and rebounds, roots anchor the tree strike, and the spider pitches its abdomen. |
| Plains | Boar drives through its hooves and lifts its tusks, stag arcs its antlers, meerkat spits from an upright stance, and wolves use separate bite, claw, and howl poses. |
| Murky Swamp | Dragonfly banks through four wings and a segmented abdomen, mosquito aims its proboscis, and snail retracts its eyestalks under its shell. |
| Caves | Bat tucks its wings into a dive, moth spreads its wings on release, and blind scorpion leads with pincers or segmented tail. |
| Desert | Sand scorpion burrows or strikes with its stinger, tarantula raises two front leg pairs before pouncing, and dust hare kicks from its rear legs. |

Critical hits have no committed gameplay event or mechanic. The reaction set
covers landed damage and direct misses. Hostile revival, victory, and level-up
have no corresponding gameplay producers. The repository has no skeleton
creature model. Visual polish and confirmation of these poses in the client
require the desktop or Android build.

| Biome plan | Creature | Model | Declared skills | Initial rig | Sweep rig |
| --- | --- | --- | --- | --- | --- |
| origin woodland | antler_stag | stag | brace, bumper_rush, smackdown_sweep | — | stag |
| origin woodland | bark_smack | barkling | smack | — | tree |
| origin woodland | bumpkin_hare | hare | bump | — | hare |
| origin woodland | field_mouse | mouse | thump | — | mouse |
| origin woodland | honey_badger | badger | eviscerate | — | badger |
| origin woodland | mire_squish | slime | squish | — | gel |
| origin woodland | moss_wolf | skin_moss_wolf | claw, pack_howl, root_leech | wolf | wolf |
| origin woodland | poison_toad | toad | poison | — | toad |
| origin woodland | scaredy_cat | cat | flee, thump | — | cat |
| origin woodland | squirrel_brigand | squirrel | pebble_spit, flee, thump_around | — | squirrel |
| origin woodland | webling_spider | spider | venom_needle, web_snare, bite | — | spider |
| origin plains | bristle_boar | boar | bumper_rush, thump, shell_guard | — | boar |
| origin plains | dust_hare | dust_hare | bump, gnat_cloud, flee | — | hare |
| origin plains | grass_wolf | wolf | bite, pack_howl, claw | wolf | wolf |
| origin plains | prairie_meerkat | meerkat | pebble_spit, flee, thump | — | meerkat |
| origin murky swamp | bog_snail | snail | shell_guard, squish, miasma_cloud | — | snail |
| origin murky swamp | dragonfly_cutter | dragonfly_cutter | rake_line, venom_needle, flee | — | dragonfly |
| origin murky swamp | mosquito_choir | mosquito_choir | venom_needle, gnat_cloud, blood_bloom | — | mosquito |
| origin caves | blind_scorpion | blind_scorpion | venom_needle, burrow, bump | — | scorpion |
| origin caves | cave_bat | bat | bite, whiteout, flee | — | bat |
| origin caves | echo_moth | moth | whiteout, gnat_cloud, flee | — | moth |
| origin desert | sand_scorpion | scorpion | venom_needle, burrow, bump | — | scorpion |
| origin desert | tarantula_nomad | tarantula | bite, web_snare, venom_needle | — | spider |
| resonance dark forest | briar_hexling | briar_hexling | hush_hex, root_leech, blood_bloom | — | tree |
| resonance dark forest | choir_wisp | wisp | mercyburst | — | wisp |
| resonance dark forest | owlshade | owlshade | whiteout, hush_hex, rake_line | — | raptor |
| resonance dark forest | snail_lantern | lantern_snail | mercyburst, shell_guard, clearbell | — | snail |
| resonance fetid swamp | carrion_dragonfly | carrion_dragonfly | rake_line, miasma_cloud, blood_bloom | — | dragonfly |
| resonance fetid swamp | gorecap_sprout | mushroom_sprout | blood_bloom | — | fungus |
| resonance fetid swamp | miasma_toad | skin_miasma_toad | sour_breath | — | toad |
| resonance fetid swamp | rotcap_elder | mushroom_elder | rot_bloom, blood_bloom, miasma_cloud | — | fungus |
| resonance fetid swamp | sludge_saint | skin_sludge_saint | mercyburst, miasma_cloud, clearbell | — | gel |
| resonance tundra | berg_wyrm | berg_wyrm | frost_fan, ice_splitter, cold_snap | — | swimmer |
| resonance tundra | ice_mote | ice_wisp | cold_snap, whiteout, mercyburst | — | wisp |
| resonance tundra | rimefang_hare | skin_rimefang_hare | ice_splitter | — | hare |
| resonance tundra | snowdrift_bison | bison | bumper_rush, rime_armor, cold_snap | — | bison |
| resonance tundra | yeti | yeti | cold_snap | — | upright |
| resonance volcanic | fire_drake | drake | flame_wave | — | drake |
| resonance volcanic | salamander | salamander_model | flame_strike, kindle_wound, cinderburst | — | reptile |
| resonance prismatic | ceiling_grudge | grudge | rocks_fall | — | construct |
| resonance prismatic | glass_lizard | glass_lizard_model | laser_stitch, venom_needle, flee, cinder_veil | — | reptile |
| resonance prismatic | prism_newt | prism_newt_model | flame_strike, cold_snap, joltspasm, clearbell | — | reptile |
| resonance prismatic | stormtick_imp | stormtick_imp | joltspasm | — | upright |
| conflict mines | drill_beetle | drill_beetle | armor_plate, bumper_rush, smack | — | beetle |
| conflict mines | pickaxe_goblin | pickaxe_goblin | smackdown_sweep, pebble_spit, battle_focus | — | upright |
| conflict mines | powder_rat | skin_powder_rat | grenade_lob, flee, bite | — | mouse |
| conflict industrial | mine_canary_revenant | mine_canary_revenant | whiteout, sour_breath, clearbell | — | raptor |
| conflict industrial | rust_loader | rust_construct | armor_plate, smackdown_sweep, suppressing_fire | — | construct |
| conflict trenches | grenadier_badger | skin_grenadier_badger | grenade_lob, eviscerate, battle_focus | — | badger |
| conflict trenches | rifle_hare | skin_rifle_hare | snap_shot, flee, battle_focus | — | hare |
| conflict trenches | shield_bison | shield_bison | armor_plate, bumper_rush, shell_guard | — | bison |
| conflict trenches | smoke_crow | smoke_crow | smoke_screen, rake_line, signal_flare | — | raptor |
| conflict trenches | trench_wolf | skin_trench_wolf | bite, pack_howl, suppressing_fire | wolf | wolf |
| conflict ship | deck_kraken | deck_kraken | smackdown_sweep, smoke_screen, bumper_rush, burst_fire | — | kraken |
| conflict ship | narwhal_gunner | narwhal_gunner | snap_shot, burst_fire, field_dressing | — | swimmer |
| conflict ship | swordfish_duelist | swordfish_duelist | rake_line, battle_focus, field_dressing | — | swimmer |
| conflict oceanside | bilge_eel | bilge_eel | joltspasm, bite, clearbell | — | swimmer |
| singularity cyber jungle | chrome_gecko | chrome_gecko_model | laser_stitch, flee, clock_up | — | reptile |
| singularity cyber jungle | holo_tarantula | skin_holo_tarantula | web_snare, laser_sweep, packet_storm | — | spider |
| singularity cyber jungle | neon_orchid | neon_orchid | blood_bloom, checksum_ward, plasma_arc | — | orchid |
| singularity cyber jungle | packet_snake | packet_snake | venom_needle, signal_jam, packet_storm | — | swimmer |
| singularity data caves | cache_bat | skin_cache_bat | whiteout, signal_jam, packet_storm | — | bat |
| singularity data caves | fork_bomb_imp | fork_bomb_imp | packet_storm, overcharge, blue_screen | — | upright |
| singularity data caves | kernel_grudge | kernel_construct | rocks_fall, null_pointer, event_horizon | — | construct |
| singularity data caves | segfault_loader | segfault_construct | smackdown_sweep, blue_screen, reboot_pulse | — | construct |
| singularity glass desert | glass_scorpion | glass_scorpion | laser_stitch, venom_needle, cinder_veil | — | scorpion |
| singularity orbital tundra | orbital_yeti | orbital_yeti | ice_splitter, laser_sweep, checksum_ward | — | upright |
| singularity null ocean | blue_screen_wisp | skin_blue_screen_wisp | mercywave, blue_screen, reboot_pulse | — | wisp |
| singularity null ocean | null_kraken | null_kraken | event_horizon, smoke_screen, packet_storm, smackdown_sweep | — | kraken |
| singularity null ocean | null_mote | null_wisp | gravity_sigh | — | wisp |
| singularity null ocean | starfire_anomaly | starfire_anomaly | starblaze, flame_wave, gravity_sigh | — | anomaly |
| Unassigned / raid | visitor_herald | visitor_herald | visitor_fall | — | upright |
| All | Playable heroes | chibi / gear_variants / hero_details | All learnable skills | humanoid | humanoid |
| Preview | Training dummy fallback | scarecrow | — | — | dummy |

Static scenery uses the oak, rock, monolith, reeds, crystal and cactus models.

Initial humanoid clips were idle, swing, cast, hit and fall. Initial quadruped clips were idle, lunge, howl, hit and fall.

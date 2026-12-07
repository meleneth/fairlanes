# frozen_string_literal: true
# Fairlanes battlefield compositions in local coordinates, facing +Z.

import_model "chibi:chibi", roles: {
  humanoid_idle: :idle, humanoid_swing: :attack, humanoid_cast: :cast,
  humanoid_hit: :hit, humanoid_fall: :death
}
import_model "chibi:gear_variants"
import_model "chibi:hero_details"

%i[oak rock monolith reeds crystal cactus].each do |prop|
  import_model "environments:#{prop}", require_mesh: true
end

import_model "creatures:scarecrow"
{
  briar_hexling: :briar_hexling,
  field_mouse: :mouse,
  bumpkin_hare: :hare,
  dust_hare: :dust_hare,
  squirrel_brigand: :squirrel,
  scaredy_cat: :cat,
  honey_badger: :badger,
  grass_wolf: :wolf,
  mire_squish: :slime,
  poison_toad: :toad,
  bark_smack: :barkling,
  webling_spider: :spider,
  tarantula_nomad: :tarantula,
  blind_scorpion: :blind_scorpion,
  sand_scorpion: :scorpion,
  glass_scorpion: :glass_scorpion,
  cave_bat: :bat,
  echo_moth: :moth,
  fire_drake: :drake,
  bog_snail: :snail,
  snail_lantern: :lantern_snail,
  choir_wisp: :wisp,
  null_mote: :null_wisp,
  ice_mote: :ice_wisp,
  bristle_boar: :boar,
  antler_stag: :stag,
  snowdrift_bison: :bison,
  shield_bison: :shield_bison,
  gorecap_sprout: :mushroom_sprout,
  rotcap_elder: :mushroom_elder,
  salamander: :salamander_model,
  glass_lizard: :glass_lizard_model,
  prism_newt: :prism_newt_model,
  chrome_gecko: :chrome_gecko_model,
  ceiling_grudge: :grudge,
  rust_loader: :rust_construct,
  kernel_grudge: :kernel_construct,
  segfault_loader: :segfault_construct,
  prairie_meerkat: :meerkat,
  moss_wolf: :skin_moss_wolf,
  rimefang_hare: :skin_rimefang_hare,
  miasma_toad: :skin_miasma_toad,
  sludge_saint: :skin_sludge_saint,
  powder_rat: :skin_powder_rat,
  rifle_hare: :skin_rifle_hare,
  trench_wolf: :skin_trench_wolf,
  grenadier_badger: :skin_grenadier_badger,
  holo_tarantula: :skin_holo_tarantula,
  cache_bat: :skin_cache_bat,
  blue_screen_wisp: :skin_blue_screen_wisp,
  dragonfly_cutter: :dragonfly_cutter,
  owlshade: :owlshade,
  mosquito_choir: :mosquito_choir,
  carrion_dragonfly: :carrion_dragonfly,
  mine_canary_revenant: :mine_canary_revenant,
  smoke_crow: :smoke_crow,
  yeti: :yeti,
  orbital_yeti: :orbital_yeti,
  stormtick_imp: :stormtick_imp,
  fork_bomb_imp: :fork_bomb_imp,
  pickaxe_goblin: :pickaxe_goblin,
  visitor_herald: :visitor_herald,
  berg_wyrm: :berg_wyrm,
  packet_snake: :packet_snake,
  bilge_eel: :bilge_eel,
  swordfish_duelist: :swordfish_duelist,
  narwhal_gunner: :narwhal_gunner,
  deck_kraken: :deck_kraken,
  null_kraken: :null_kraken,
  drill_beetle: :drill_beetle,
  neon_orchid: :neon_orchid,
  starfire_anomaly: :starfire_anomaly,
}.each do |kind, visual|
  import_model "creatures:#{visual}"
  monster_model kind, of: visual
end

animation_catalog(File.expand_path("animation/hero_clips.rb", __dir__))
animation_catalog(File.expand_path("animation/actions.rb", __dir__))

scene :woodland_clearing do
  formation
  part :terrain, shape: :plane, at: [0,0,0], size: [14,1,14], material: :ground, repeat: 7
  [[-6.1,-4.5],[-5.8,2.0],[-7.1,7.8],[-4.7,12.0],
   [6.0,-1.0],[7.2,4.8],[5.4,10.5],[9.0,15.0]].each_with_index do |(x,z),i|
    facing = x.positive? ? -1 : 1
    instance :"tree_#{i}", of: :oak, at: [x,0,z], facing: facing
    instance :"rock_#{i}", of: :rock, at: [x-0.65*facing,0,z+0.65], facing: facing if i % 3 != 1
  end
end

# Distinct fixed landmark arrangements, using a shared prototype prop kit.
{
  woodland_ancient_grove: [[0.55,0.77,0.42], :oak, :rock, 1.0, 1.0, [-5,-2,1,4]],
  woodland_overgrown_ruins: [[0.55,0.67,0.43], :monolith, :oak, 0.85, 1.0, [-5,0,5]],
  plains_open_grassland: [[0.81,0.87,0.48], :reeds, :rock, 1.0, 1.0, [-5,-1,4]],
  plains_standing_stones: [[0.75,0.78,0.43], :monolith, :rock, 1.0, 1.0, [-4,0,4]],
  plains_narrow_ravine: [[0.68,0.60,0.41], :rock, :monolith, 0.65, 0.85, [-5,-2,1,4]],
  swamp_sunken_causeway: [[0.32,0.46,0.34], :monolith, :reeds, 0.8, 1.0, [-5,-2,2,5]],
  swamp_rotwood_hollow: [[0.35,0.48,0.29], :oak, :reeds, 1.0, 1.0, [-4,0,4]],
  swamp_bog_islands: [[0.29,0.43,0.39], :reeds, :rock, 0.85, 0.9, [-5,-1,3]],
  caves_crystal_cavern: [[0.35,0.39,0.49], :crystal, :rock, 1.0, 1.0, [-5,-2,2,5]],
  caves_fungal_grotto: [[0.40,0.36,0.49], :mushroom_elder, :crystal, 1.0, 1.0, [-4,0,4]],
  caves_underground_chasm: [[0.32,0.33,0.37], :rock, :crystal, 0.65, 0.85, [-5,-2,1,4]],
  desert_dune_basin: [[0.95,0.75,0.45], :cactus, :rock, 1.0, 1.0, [-5,0,5]],
  desert_buried_temple: [[0.86,0.67,0.43], :monolith, :cactus, 1.0, 1.0, [-4,0,4]],
  desert_rocky_canyon: [[0.82,0.53,0.36], :rock, :monolith, 0.8, 0.9, [-5,-2,1,4]]
}.each do |name,(tint,landmark,detail,width,depth,rows)|
  scene name do
    formation width: width, depth: depth
    part :terrain, shape: :plane, at: [0,0,0], size: [14,1,14], material: :ground, repeat: 7, tint: tint
    # Content-only seeded variation: independent sides, gaps, staggered depth,
    # and a rotated landmark/detail cluster on the right. Never use combat RNG.
    random = Random.new(name.to_s.each_byte.reduce(0) { |hash,byte| (hash*31+byte) & 0xffffffff })
    [-1,1].each_with_index do |side,side_index|
      facing = -side
      slots = rows + [8,12,17]
      gap = random.rand(rows.length)
      slots.each_with_index do |z,row|
        next if row == gap || (row >= rows.length && random.rand < 0.22)
        x = side*(5.8 + random.rand*1.8 + [z-6,0].max*0.22)
        depth_z = z + random.rand(-0.85..0.85)
        instance :"landmark_#{side_index}_#{row}", of: landmark, at: [x,0,depth_z], facing: facing
        if (landmark == :cactus && detail == :rock) || random.rand < 0.70
          instance :"detail_#{side_index}_#{row}", of: detail,
            at: [x+0.95*facing,0,depth_z+0.6*facing], facing: facing
        end
      end
    end
  end
end

# frozen_string_literal: true

# Heavy limbs lead the constructs' strikes. Upright beasts have a longer
# reach, a compressed crouch, and a slower shoulder recovery.
{ construct: %i[grudge rust_construct kernel_construct segfault_construct],
  upright: %i[yeti orbital_yeti stormtick_imp fork_bomb_imp pickaxe_goblin visitor_herald] }.each do |family, models|
  rigid = family == :construct
  joints = [
    [:body, :root, [0, 0.64, 0], /\A(torso|body|mantle)\z/],
    [:head, :body, [0, 1.38, 0.02], /\A(head|eye_\d|horn_\d|helmet|visor)\z/],
    [:core, :body, [0, 1.03, 0.38], /\A(?:chest_)?core\z/]
  ]
  [-1, 1].each_with_index do |side, i|
    width = rigid ? 0.63 : 0.60
    joints << [:"arm_#{i}", :body, [side * width, 1.18, 0], /\A(shoulder|arm|joint)_#{i}\z/]
    joints << [:"fist_#{i}", :"arm_#{i}", [side * (width + 0.11), rigid ? 0.61 : 0.49, 0.07],
               i.zero? ? "fist_0" : /\A(fist_1|pick_handle|pick_head)\z/]
    joints << [:"leg_#{i}", :body, [side * 0.26, 0.59, 0], /\A(leg|foot)_#{i}\z/]
  end
  articulated family, models, joints
  wind = rigid ? 315 : 238
  creature_motion family, support: true, pace: [wind, wind + 120, wind + 269, wind + 508],
    idle: { body: move(0, rigid ? -0.009 : 0.042, 0), head: rotate(0, 7), core: stretch(1.12, 1.12, 1.05) },
    alert: { head: rotate(-9, -23), arm_0: rotate(-9, 3, -12), core: stretch(1.25, 1.25, 1.12) },
    windup: { body: move(0, -0.08, -0.08).merge(rotate(-13, 18)), arm_1: rotate(116, 8, 21),
              arm_0: rotate(rigid ? 63 : 12, 0, -26), fist_1: rotate(-23), leg_1: rotate(-13) },
    contact: { body: move(0, -0.15, 0.17).merge(rotate(24, -19)), arm_1: rotate(42, -19, -12),
               arm_0: rotate(rigid ? 43 : 12), fist_1: rotate(16), leg_0: rotate(-21) },
    settle: { body: move(0, -0.045, 0.09).merge(rotate(8)), arm_1: rotate(24, 8, -10), head: rotate(-12) },
    charge: { body: move(0, 0.07, -0.03).merge(rotate(-13)), arm_0: rotate(63, -9, -32),
              arm_1: rotate(68, 9, 32), core: stretch(1.2, 1.25, 1.15) },
    release: { body: rotate(12), arm_0: rotate(37, 17, -52), arm_1: rotate(39, -17, 52),
               core: stretch(1.35, 1.35, 1.27) },
    recoil: { body: move(0, -0.025, -0.065).merge(rotate(-10, 3, 8)), head: rotate(-15),
              arm_1: rotate(-11, 5, 15) },
    fallen: { body: move(0, -0.36, -0.09).merge(rotate(rigid ? 81 : -76, 3, 11)),
              arm_0: rotate(21, 0, -44), arm_1: rotate(45, 0, 47), leg_1: rotate(32), head: rotate(14) }
  brace = { body: move(0, -0.11, -0.03), arm_0: rotate(65, 20, -15), arm_1: rotate(68, -20, 15),
            fist_0: rotate(-22), fist_1: rotate(-20), head: rotate(17) }
  phrase family, :guard, 690, { 210 => brace, 475 => brace, 690 => brace.transform_values { neutral } }, transition: 55
  phrase family, :ranged, 600, {
    213 => { body: rotate(-9, 16), arm_1: rotate(76, -5, 8), arm_0: rotate(38, 15, -10) },
    272 => { body: move(0, 0.014, -0.085).merge(rotate(-14, 2)), arm_1: rotate(88), fist_1: rotate(-21) },
    390 => { body: rotate(-6, -8), arm_1: rotate(65), fist_1: rotate(13) },
    600 => { body: neutral, arm_1: neutral, arm_0: neutral, fist_1: neutral }
  }, transition: 52
end

articulated :fungus, %i[mushroom_sprout mushroom_elder], [
  [:stalk, :root, [0, 0.11, 0], /\A(stalk|eye_\d)\z/],
  [:cap, :stalk, [0, 0.82, 0], /\A(cap|cap_spot_\d)\z/],
  [:spores, :cap, [0, 1.27, -0.11], "spore_crown"],
  [:left_arm, :stalk, [-0.29, 0.52, 0], "arm_0"],
  [:right_arm, :stalk, [0.29, 0.52, 0], "arm_1"],
  [:left_foot, :root, [-0.16, 0.16, 0.05], "foot_0"],
  [:right_foot, :root, [0.16, 0.16, 0.05], "foot_1"]
]
creature_motion :fungus, pace: [213, 325, 463, 655],
  idle: { stalk: rotate(0, 0, 3), cap: rotate(0, 0, -7), spores: move(0, 0.035, 0) },
  alert: { stalk: rotate(-4, 0, -9), cap: rotate(9, 0, 16), spores: rotate(-12, 0, -15) },
  windup: { stalk: rotate(-24).merge(stretch(1.04, 0.89, 1.05)), cap: rotate(-14), right_arm: rotate(0, 0, 31) },
  contact: { stalk: rotate(31).merge(stretch(0.94, 1.10, 0.95)), cap: rotate(13), right_arm: rotate(53) },
  settle: { stalk: rotate(11), cap: rotate(-16), spores: rotate(26) },
  charge: { stalk: stretch(1.16, 0.78, 1.13), cap: stretch(0.88, 1.16, 0.87), spores: move(0, -0.07, 0) },
  release: { stalk: stretch(0.90, 1.16, 0.91), cap: stretch(1.23, 0.87, 1.24), spores: move(0, 0.22, 0) },
  recoil: { stalk: rotate(-12, 0, -11), cap: rotate(-16, 0, 9) },
  fallen: { stalk: rotate(0, 0, 74).merge(stretch(1.12, 0.72, 1.02)),
            cap: rotate(11, 0, -34), spores: rotate(0, 22, -38) }

reptile_joints = [
  [:body, :root, [0, 0.38, 0], /\A(body|crest_\d)\z/],
  [:head, :body, [0, 0.44, 0.39], /\A(head|eye_\d)\z/],
  [:jaw, :head, [0, 0.39, 0.56], "muzzle"]
]
[-1, 1].each_with_index do |side, i|
  [-1, 1].each_with_index do |rank, j|
    leg = :"leg_#{i}_#{j}"
    reptile_joints << [leg, :body, [side * 0.28, 0.29, rank * 0.37], leg.to_s]
    reptile_joints << [:"foot_#{i}_#{j}", leg, [side * 0.52, 0.19, rank * 0.37 + 0.02], "foot_#{i}_#{j}"]
  end
end
4.times do |i|
  reptile_joints << [:"tail_#{i}", i.zero? ? :body : :"tail_#{i - 1}", [i * 0.04, 0.38 - i * 0.055, -0.51 - i * 0.17], "tail_#{i}"]
end
articulated :reptile, %i[salamander_model glass_lizard_model prism_newt_model chrome_gecko_model], reptile_joints
creature_motion :reptile, ranged: true, support: true, guard: true, pace: [169, 236, 364, 522],
  idle: { body: rotate(0, 4), head: rotate(-5, -7), tail_0: rotate(0, -8), tail_2: rotate(0, 12) },
  alert: { head: rotate(-16, 16), tail_0: rotate(0, 14), tail_2: rotate(-16, -16) },
  windup: { body: move(-0.05, -0.065, -0.10).merge(rotate(0, 17)), jaw: rotate(25), tail_0: rotate(0, -31) },
  contact: { body: move(0.03, 0.035, 0.29).merge(rotate(9, -14)), head: rotate(-9), jaw: rotate(-6), tail_0: rotate(0, 24) },
  settle: { body: move(0, -0.02, 0.13), leg_0_1: rotate(0, 24), leg_1_0: rotate(0, -23), tail_2: rotate(0, 35) },
  charge: { body: move(0, -0.035, -0.035), head: rotate(-17), jaw: rotate(22), tail_0: rotate(-10, 16) },
  release: { head: rotate(23).merge(move(0, 0, 0.11)), jaw: rotate(37), tail_0: rotate(9, -19) },
  recoil: { head: rotate(-12, 20), tail_0: rotate(0, -28), tail_2: rotate(0, 25) },
  fallen: { body: move(0, -0.13, 0).merge(rotate(3, 0, 60)), jaw: rotate(14),
            leg_0_1: rotate(0, 23, 27), leg_1_1: rotate(0, -16, -34), tail_1: rotate(0, -37) }

# Ethereal bodies float around a center that remains readable while their
# satellites rotate, spread, and collapse inward.
%i[wisp anomaly].each do |family|
  models = family == :wisp ? %i[wisp null_wisp ice_wisp skin_blue_screen_wisp] : [:starfire_anomaly]
  height = family == :wisp ? 1.07 : 1.12
  articulated family, models, [
    [:core, :root, [0, height, 0], /\A(core|eye_\d)\z/],
    [:crown, :core, [0, height + 0.30, 0], "crown"],
    [:orbit, :core, [0, height, 0], /\Asatellite_\d+\z/],
    [:trail, :core, [0, height - 0.25, 0], "trail"]
  ]
  creature_motion family, pace: [185, 335, 451, 725],
    idle: { core: move(0, 0.09, 0), orbit: rotate(0, 0, 29), trail: rotate(10) },
    alert: { core: move(0, 0.13, 0).merge(rotate(0, 10)), orbit: rotate(15, 0, -38), crown: rotate(0, -16) },
    windup: { core: move(0, 0.10, -0.12), orbit: stretch(0.72, 0.76, 0.75), trail: rotate(-24) },
    contact: { core: move(0, -0.065, 0.24), orbit: rotate(17, 24, 78).merge(stretch(1.24, 1.20, 1.28)) },
    settle: { core: move(0, 0.045, 0.05), orbit: rotate(0, 13, 111), trail: rotate(20) },
    charge: { core: move(0, 0.13, -0.03).merge(stretch(1.16, 1.13, 1.14)), orbit: rotate(20, 0, -69).merge(stretch(0.72, 0.72, 0.72)) },
    release: { core: stretch(0.92, 0.86, 0.93), orbit: rotate(0, 17, 66).merge(stretch(1.37, 1.34, 1.34)), crown: move(0, 0.12, 0) },
    recoil: { core: move(0, -0.06, -0.07).merge(rotate(0, 0, 12)), orbit: rotate(0, -14, -20) },
    fallen: { core: move(0, -0.77, 0).merge(stretch(0.47, 0.34, 0.43)), orbit: stretch(0.40, 0.47, 0.40), crown: rotate(27) }
  phrase family, :support, 990, {
    320 => { core: move(0, -0.07, 0), orbit: stretch(0.80, 0.80, 0.80) },
    533 => { core: move(0, 0.17, 0), orbit: stretch(1.37, 1.22, 1.37).merge(rotate(0, 0, 35)), crown: move(0, 0.15, 0) },
    715 => { core: move(0, 0.12, 0), orbit: stretch(1.15, 1.13, 1.15).merge(rotate(0, 0, 24)) },
    990 => { core: neutral, orbit: neutral, crown: neutral }
  }, transition: 65
end

swimmer_joints = [
  [:body, :root, [0, 0.66, 0.41], /\A(segment_0|dorsal)\z/],
  [:head, :body, [0, 0.78, 0.53], /\A(head|eye_\d|snout|scope)\z/],
  [:fin_0, :body, [-0.20, 0.70, 0.06], "fin_0"],
  [:fin_1, :body, [0.20, 0.70, 0.06], "fin_1"]
]
(1..6).each do |i|
  swimmer_joints << [:"segment_#{i}", i == 1 ? :body : :"segment_#{i - 1}",
    [0.25 * Math.sin((i - 0.5) * 0.8), 0.64 + 0.18 * Math.sin((i - 0.5) * 0.7), 0.58 - i * 0.23],
    i == 6 ? /\A(segment_6|tail_\d)\z/ : "segment_#{i}"]
end
articulated :swimmer, %i[berg_wyrm packet_snake bilge_eel swordfish_duelist narwhal_gunner], swimmer_joints
creature_motion :swimmer, support: true, guard: true, pace: [211, 335, 461, 680],
  idle: { body: move(0, 0.041, 0), head: rotate(0, 7), segment_2: rotate(0, -11), segment_4: rotate(0, 14), segment_6: rotate(0, 11) },
  alert: { head: rotate(-13, -19), segment_1: rotate(0, 14), segment_3: rotate(0, -20), fin_1: rotate(0, 0, -24) },
  windup: { body: move(-0.12, 0.07, -0.14).merge(rotate(-10, 22)),
            segment_1: rotate(0, -31), segment_3: rotate(0, 38), segment_5: rotate(0, -23) },
  contact: { body: move(0.08, 0.04, 0.38).merge(rotate(12, -26)), head: rotate(-9, -12),
             segment_1: rotate(0, 24), segment_3: rotate(0, -29), segment_5: rotate(0, 22) },
  settle: { body: move(0, 0.055, 0.16), segment_2: rotate(0, -23), segment_4: rotate(0, 32), segment_6: rotate(0, -31) },
  charge: { body: rotate(-20), head: rotate(-17), fin_0: rotate(0, 0, -22), fin_1: rotate(0, 0, 22) },
  release: { body: move(0, -0.06, 0.17), head: rotate(27), segment_3: rotate(0, 26) },
  recoil: { body: move(0, -0.05, -0.095), head: rotate(-16, 12), segment_1: rotate(0, 20), segment_4: rotate(0, -26) },
  fallen: { body: move(0, -0.39, 0).merge(rotate(6, 0, 70)), head: rotate(12),
            segment_1: rotate(-22, 22), segment_3: rotate(11, -38), segment_5: rotate(0, 36) }
phrase :swimmer, :ranged, 625, {
  210 => { body: rotate(-7).merge(move(0, 0.07, 0.03)), head: rotate(-9), fin_0: rotate(0, 0, 22), fin_1: rotate(0, 0, -22) },
  257 => { body: move(0, 0.035, -0.15), head: rotate(8), segment_1: rotate(12), segment_3: rotate(-14) },
  625 => %i[body head fin_0 fin_1 segment_1 segment_3].to_h { |joint| [joint, neutral] }
}, transition: 50

kraken_joints = [[:mantle, :root, [0, 0.59, 0], /\A(mantle|eye_\d)\z/]]
8.times do |i|
  angle = i * Math::PI / 4
  3.times do |j|
    radius = 0.21 + j * 0.25
    id = :"tentacle_#{i}_#{j}"
    kraken_joints << [id, j.zero? ? :mantle : :"tentacle_#{i}_#{j - 1}",
                      [Math.cos(angle) * radius, 0.65 - j * 0.17, Math.sin(angle) * radius], id.to_s]
  end
end
articulated :kraken, %i[deck_kraken null_kraken], kraken_joints
creature_motion :kraken, ranged: true, pace: [290, 439, 550, 830],
  idle: { mantle: move(0, 0.04, 0), tentacle_0_1: rotate(0, -6, 12), tentacle_4_1: rotate(0, 11, -12),
          tentacle_2_2: rotate(14), tentacle_6_2: rotate(-17) },
  alert: { mantle: rotate(-7, 11), tentacle_0_1: rotate(0, 14, 28), tentacle_4_1: rotate(0, -14, -27) },
  windup: { mantle: rotate(-10, 27), tentacle_1_0: rotate(-24, 35, 21), tentacle_2_0: rotate(-57, 23),
            tentacle_3_0: rotate(-36, 18, -23), tentacle_2_1: rotate(41) },
  contact: { mantle: rotate(10, -24), tentacle_1_0: rotate(-14, -38, -17), tentacle_2_0: rotate(-17, -34),
             tentacle_3_0: rotate(-8, -32, 14), tentacle_2_1: rotate(-28) },
  settle: { mantle: rotate(4, -12), tentacle_0_2: rotate(0, 20, 32), tentacle_1_2: rotate(21, 19), tentacle_3_2: rotate(14, -21) },
  charge: { mantle: stretch(0.90, 1.15, 0.91), tentacle_2_0: rotate(-45), tentacle_6_0: rotate(45),
            tentacle_0_0: rotate(0, 0, 44), tentacle_4_0: rotate(0, 0, -44) },
  release: { mantle: stretch(1.14, 0.86, 1.13), tentacle_2_0: rotate(25), tentacle_6_0: rotate(-25),
             tentacle_0_0: rotate(0, 0, -22), tentacle_4_0: rotate(0, 0, 22) },
  recoil: { mantle: move(0, -0.04, -0.09).merge(rotate(-11, 0, 9)), tentacle_2_2: rotate(27) },
  fallen: { mantle: move(0, -0.29, 0).merge(stretch(1.14, 0.61, 1.13)),
            tentacle_2_0: rotate(24), tentacle_6_0: rotate(-24), tentacle_0_0: rotate(0, 0, -24), tentacle_4_0: rotate(0, 0, 24) }

beetle_joints = [
  [:body, :root, [0, 0.46, -0.1], /\A(body|seam)\z/],
  [:head, :body, [0, 0.43, 0.29], /\A(head|eye_\d)\z/],
  [:bit, :head, [0, 0.54, 0.62], "drill"],
  [:shell_0, :body, [-0.11, 0.65, -0.19], "shell_0"],
  [:shell_1, :body, [0.11, 0.65, -0.19], "shell_1"]
]
[-1, 1].each_with_index do |side, i|
  3.times do |j|
    z = -0.47 + j * 0.31
    leg = :"leg_#{i}_#{j}"
    beetle_joints << [leg, :body, [side * 0.28, 0.39, z], leg.to_s]
    beetle_joints << [:"foot_#{i}_#{j}", leg, [side * 0.60, 0.30, z], "foot_#{i}_#{j}"]
  end
end
articulated :beetle, [:drill_beetle], beetle_joints
creature_motion :beetle, pace: [270, 395, 500, 700],
  idle: { bit: rotate(0, 0, 17), head: rotate(6, 8), shell_0: rotate(0, 0, -6) },
  alert: { shell_0: rotate(0, 0, -18), shell_1: rotate(0, 0, 18), bit: rotate(0, 0, 78) },
  windup: { body: move(0, -0.07, -0.15), head: rotate(-13), bit: rotate(0, 0, 84), leg_0_2: rotate(0, 0, 27) },
  contact: { body: move(0, 0.02, 0.33), head: rotate(10), bit: rotate(0, 0, 246), leg_0_2: rotate(0, 20, -12) },
  settle: { body: move(0, -0.03, 0.15), bit: rotate(0, 0, 337), shell_1: rotate(0, 0, 14) },
  charge: { shell_0: rotate(0, 0, -34), shell_1: rotate(0, 0, 34), head: rotate(-17) },
  release: { shell_0: rotate(0, 0, 14), shell_1: rotate(0, 0, -14), body: move(0, -0.04, 0.10) },
  recoil: { body: move(0, -0.028, -0.073), bit: rotate(0, 0, -29), shell_0: rotate(0, 0, -17) },
  fallen: { body: move(0, -0.14, 0).merge(rotate(11, 0, 157)), leg_0_0: rotate(0, 0, 35), leg_1_2: rotate(0, 0, -50) }
plated = { body: move(0, -0.095, 0), head: move(0, 0, -0.15), shell_0: rotate(0, 0, 18), shell_1: rotate(0, 0, -18) }
phrase :beetle, :guard, 730, { 220 => plated, 515 => plated, 730 => plated.transform_values { neutral } }, transition: 55

orchid_joints = [
  [:stem, :root, [0, 0.13, 0], "stem"],
  [:bloom, :stem, [0, 1.29, 0], "core"],
  [:roots, :root, [0, 0.12, 0], /\Aroot_\d\z/]
]
6.times do |i|
  angle = i * Math::PI / 3
  orchid_joints << [:"petal_#{i}", :bloom, [0.19 * Math.cos(angle), 1.38 + 0.19 * Math.sin(angle), 0], "petal_#{i}"]
end
articulated :orchid, [:neon_orchid], orchid_joints
closed = 6.times.to_h { |i| [:"petal_#{i}", rotate(-27 * Math.sin(i * Math::PI / 3), 53 * Math.cos(i * Math::PI / 3))] }
open = 6.times.to_h { |i| [:"petal_#{i}", rotate(13 * Math.sin(i * Math::PI / 3), -24 * Math.cos(i * Math::PI / 3))] }
creature_motion :orchid, ranged: true, support: true, pace: [225, 325, 450, 700],
  idle: { stem: rotate(0, 0, 4), bloom: rotate(0, 0, -12) },
  alert: { stem: rotate(-4, 0, -7), bloom: rotate(-10, 13, 13) }.merge(open),
  windup: { stem: rotate(-18), bloom: rotate(-12) }.merge(closed),
  contact: { stem: rotate(24), bloom: rotate(7) }.merge(open),
  settle: { stem: rotate(7), bloom: rotate(-11, 0, -12) },
  charge: { stem: stretch(0.93, 1.12, 0.93), bloom: rotate(-10, 0, 18) }.merge(closed),
  release: { stem: rotate(15), bloom: stretch(1.26, 1.26, 1.18).merge(rotate(14, 0, -21)) }.merge(open),
  recoil: { stem: rotate(-8, 0, 10), bloom: rotate(-14, 12) },
  fallen: { stem: rotate(0, 0, 77), bloom: rotate(0, 0, -39) }.merge(closed)

articulated :dummy, [:scarecrow], [
  [:post, :root, [0, 0.04, 0], "post"],
  [:crossbar, :post, [0, 1.15, 0], /\A(crossbar|shirt|target|bullseye)\z/],
  [:head, :crossbar, [0, 1.43, 0], /\A(head|hat)\z/]
]
creature_motion :dummy, pace: [220, 332, 463, 690],
  idle: { crossbar: rotate(0, 0, 2), head: rotate(0, 3) },
  alert: { crossbar: rotate(0, 0, -7), head: rotate(0, -16, 6) },
  windup: { post: rotate(-6), crossbar: rotate(0, 37, 5) },
  contact: { post: rotate(12), crossbar: rotate(0, -36, -9) },
  settle: { post: rotate(5), crossbar: rotate(0, -13, 6) },
  charge: { post: rotate(-10), head: rotate(-15) },
  release: { post: rotate(13), head: rotate(21) },
  recoil: { post: rotate(-15, 0, 3), crossbar: rotate(0, 19), head: rotate(12) },
  fallen: { post: rotate(0, 0, 89), crossbar: rotate(0, 13), head: rotate(11, 0, 9) }

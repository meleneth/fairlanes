# frozen_string_literal: true

# Small mammals. The spine supports four paired limbs. The tail is a
# counterweight and the ears continue moving after the torso has settled.
%i[mouse hare cat badger squirrel].each do |family|
  models = {
    mouse: %i[mouse skin_powder_rat], hare: %i[hare dust_hare skin_rimefang_hare skin_rifle_hare]
  }.fetch(family, [family])
  models += [:skin_grenadier_badger] if family == :badger
  y, z, width = {
    mouse: [0.42, 0.53, 0.23], hare: [0.55, 0.53, 0.28], cat: [0.51, 0.65, 0.23],
    badger: [0.54, 0.68, 0.38], squirrel: [0.58, 0.39, 0.21]
  }.fetch(family)
  articulated family, models, [
    [:body, :root, [0, y, 0], /\A(body|mantle|satchel)\z/],
    [:head, :body, [0, y + 0.10, z * 0.55], /\A(head|eye_\d|muzzle|nose|crown|fang_\d)\z/],
    [:left_ear, :head, [-0.18, y + 0.36, z * 0.72], /\A(?:inner_)?ear_0\z/],
    [:right_ear, :head, [0.18, y + 0.36, z * 0.72], /\A(?:inner_)?ear_1\z/],
    [:tail, :body, [0, y - 0.04, -z * 0.7], /\Atail(?:_[01])?\z/],
    [:tail_tip, :tail, [0, family == :squirrel ? 0.92 : y, -z - 0.28], /\Atail_[23]\z/],
    [:left_front, :body, [-width, y - 0.08, z * 0.58], "paw_0_1"],
    [:right_front, :body, [width, y - 0.08, z * 0.58], "paw_1_1"],
    [:left_hind, :body, [-width, y - 0.09, -z * 0.58], /\A(paw_0_0|haunch_0)\z/],
    [:right_hind, :body, [width, y - 0.09, -z * 0.58], /\A(paw_1_0|haunch_1)\z/],
    [:held, :right_front, [width, 0.30, z * 0.58], /\Arifle_/]
  ]

  hold = family == :badger ? 225 : 130
  reach, rise, roll = {
    mouse: [0.21, 0.12, 6], hare: [0.34, 0.27, 0], cat: [0.32, 0.11, -11],
    badger: [0.30, 0.02, 15], squirrel: [0.18, 0.20, -8]
  }.fetch(family)
  impact = hold + 98
  duration = impact + 230
  motion family, :idle, 2000, {
    body: { 530 => stretch(1.02, 1.035, 1.02), 2000 => neutral },
    head: { 480 => rotate(7, -5), 1300 => rotate(-3, 7), 2000 => neutral },
    tail: { 790 => rotate(0, 9), 1550 => rotate(0, -10), 2000 => neutral }
  }, role: :idle, loop: true, transition: 105
  motion family, :alert, 2300, {
    head: { 490 => rotate(-13, -14), 710 => rotate(-11, 18), 1240 => rotate(-5, 13), 2300 => neutral },
    left_ear: { 530 => rotate(-19), 790 => rotate(14), 1150 => neutral },
    right_ear: { 740 => rotate(-18), 1050 => neutral },
    tail_tip: { 840 => rotate(0, -22), 1300 => rotate(0, 13), 2300 => neutral }
  }, loop: true, transition: 105
  motion family, :attack, duration, {
    body: { hold => move(0, -0.085, -0.12).merge(rotate(-11, 0, -roll)),
            impact => move(0, rise, reach).merge(rotate(19, 0, roll)),
            impact + 90 => move(0, 0, reach * 0.6).merge(rotate(-5)),
            duration => neutral },
    head: { hold => rotate(-14), impact + 24 => rotate(12), duration => neutral },
    right_front: { hold => rotate(19), impact => rotate(-59, 0, -roll), duration => neutral },
    left_hind: { hold => rotate(-21), impact => rotate(26), duration => neutral },
    right_hind: { hold => rotate(-20), impact + 28 => rotate(29), duration => neutral },
    tail: { hold => rotate(23), impact + 45 => rotate(-24), duration => neutral }
  }, role: :attack, transition: 48
  motion family, :cast, 650, {
    body: { 230 => move(0, 0.095, -0.04).merge(rotate(-18)), 390 => rotate(8), 650 => neutral },
    head: { 240 => rotate(-24), 360 => rotate(16), 455 => rotate(11), 650 => neutral },
    left_ear: { 250 => rotate(19), 430 => rotate(-23), 650 => neutral },
    right_ear: { 270 => rotate(15), 455 => rotate(-21), 650 => neutral }
  }, role: :cast, transition: 65
  motion family, :ranged, 520, {
    body: { 150 => move(0, -0.01, 0.02).merge(rotate(-8, -12)), 212 => move(0, 0.025, -0.10), 520 => neutral },
    head: { 154 => rotate(-14), 205 => rotate(17), 295 => rotate(-5), 520 => neutral },
    held: { 150 => rotate(-17, 10), 212 => rotate(-35, 8), 520 => neutral },
    tail: { 242 => rotate(-17, 12), 520 => neutral }
  }, transition: 45
  motion family, :guard, 590, {
    body: { 145 => move(0, -0.11, -0.07), 385 => move(0, -0.11, -0.07), 590 => neutral },
    head: { 175 => rotate(22), 410 => rotate(21), 590 => neutral },
    left_ear: { 155 => rotate(35), 420 => rotate(32), 590 => neutral },
    right_ear: { 155 => rotate(35), 420 => rotate(32), 590 => neutral }
  }, transition: 50
  motion family, :hit, 235, {
    body: { 55 => move(0, -0.04, -0.08), 235 => neutral },
    head: { 66 => rotate(-14, 17), 235 => neutral },
    tail: { 92 => rotate(-17, -12), 235 => neutral }
  }, role: :hit, layer: :impact, additive: true, transition: 25,
     mask: { body: 0.75, head: 1, tail: 0.7 }
  phrase family, :evade, 360, {
    78 => { body: move(0.19, rise * 0.39, -0.07).merge(rotate(-8, 11, -15)), tail: rotate(0, -24) },
    173 => { body: move(0.10, 0, -0.06), tail: rotate(0, 16) },
    360 => { body: neutral, tail: neutral }
  }, additive: true, layer: :evasion, mask: { body: 1, tail: 0.8 }, transition: 24
  motion family, :death, 570, {
    body: { 152 => move(0, -0.07, 0.02).merge(rotate(7, 0, 17)),
            409 => move(-0.08, -y * 0.43, 0.01).merge(rotate(6, 0, 88)),
            570 => move(-0.08, -y * 0.43, 0.01).merge(rotate(5, 0, 84)) },
    head: { 225 => rotate(-19, 0, -17), 570 => rotate(4, 0, 9) },
    right_front: { 300 => rotate(26), 570 => rotate(16) },
    right_hind: { 350 => rotate(-29), 570 => rotate(-22) },
    tail: { 416 => rotate(31, 10), 570 => rotate(8, 5) }
  }, role: :death, transition: 47
end

# A plant stays rooted while its branches and crown whip through the strike.
articulated :tree, %i[barkling briar_hexling], [
  [:trunk, :root, [0, 0.23, 0], "trunk"],
  [:head, :trunk, [0, 1.16, 0], /\A(head|eye_\d)\z/],
  [:crown, :head, [0, 1.60, 0], "foliage"],
  [:left_branch, :trunk, [-0.44, 1.12, 0], "branch_0"],
  [:right_branch, :trunk, [0.44, 1.12, 0], "branch_1"],
  [:left_root, :root, [-0.17, 0.19, 0], "root_0"],
  [:right_root, :root, [0.17, 0.19, 0], "root_1"]
]
motion :tree, :idle, 2800, {
  trunk: { 740 => rotate(-1, -2, -3), 2020 => rotate(2, 2, 3), 2800 => neutral },
  crown: { 920 => rotate(3, 0, 5), 2200 => rotate(-3, 0, -6), 2800 => neutral }
}, role: :idle, loop: true, transition: 150
motion :tree, :alert, 3200, {
  head: { 630 => rotate(-7, -14, 4), 1700 => rotate(1, 17, -4), 3200 => neutral },
  left_branch: { 990 => rotate(14, 1, -15), 2030 => rotate(6), 3200 => neutral }
}, loop: true, transition: 150
motion :tree, :attack, 740, {
  trunk: { 265 => rotate(-9, 21, -8), 365 => rotate(15, -26, 7), 480 => rotate(10, -14, 4), 740 => neutral },
  right_branch: { 279 => rotate(-19, -11, 42), 391 => rotate(78, -25, -12), 550 => rotate(23), 740 => neutral },
  crown: { 271 => rotate(10, -11), 411 => rotate(-13, 17), 570 => rotate(7), 740 => neutral }
}, role: :attack, transition: 75
motion :tree, :cast, 810, {
  trunk: { 306 => rotate(-12), 467 => rotate(11), 810 => neutral },
  left_branch: { 300 => rotate(15, 0, -49), 480 => rotate(46, -25, -16), 810 => neutral },
  right_branch: { 330 => rotate(12, 0, 52), 495 => rotate(45, 25, 12), 810 => neutral },
  crown: { 328 => stretch(1.12, 1.04, 1.12), 540 => stretch(0.96, 1.05, 0.96), 810 => neutral }
}, role: :cast, transition: 80
motion :tree, :hit, 315, {
  trunk: { 70 => rotate(-9, 7, 5), 170 => rotate(4, -3, -2), 315 => neutral },
  crown: { 105 => rotate(-17, 0, 6), 220 => rotate(8), 315 => neutral }
}, role: :hit, layer: :impact, additive: true, mask: { trunk: 1, crown: 0.9 }
motion :tree, :death, 880, {
  trunk: { 215 => rotate(-10, 0, 9), 700 => rotate(-77, 0, 17), 880 => rotate(-85, 0, 18) },
  left_branch: { 650 => rotate(25, 0, -36), 880 => rotate(12, 0, -26) },
  right_root: { 350 => rotate(-15), 880 => neutral },
  crown: { 720 => rotate(-19), 880 => rotate(-6) }
}, role: :death, transition: 65

articulated :gel, %i[slime skin_sludge_saint], [
  [:mass, :root, [0, 0.12, 0], "body"],
  [:crown, :mass, [0, 0.61, 0], /\A(crown|eye_\d|frond_\d)\z/],
  [:left_lobe, :mass, [-0.38, 0.39, 0], "arm_0"],
  [:right_lobe, :mass, [0.38, 0.39, 0], "arm_1"]
]
creature_motion :gel, support: true, pace: [210, 340, 460, 700],
  idle: { mass: stretch(1.07, 0.90, 1.05), crown: rotate(-6) },
  alert: { mass: stretch(0.92, 1.16, 0.93), crown: rotate(0, 18, -6) },
  windup: { mass: stretch(1.20, 0.62, 1.15).merge(move(0, 0, -0.12)) },
  contact: { mass: stretch(0.91, 1.20, 1.27).merge(move(0, 0.15, 0.36)), crown: rotate(24) },
  settle: { mass: stretch(1.21, 0.73, 1.10).merge(move(0, 0, 0.19)), crown: rotate(-12) },
  charge: { mass: stretch(0.82, 1.26, 0.82), left_lobe: rotate(0, 0, -32), right_lobe: rotate(0, 0, 32) },
  release: { mass: stretch(1.19, 0.86, 1.19), left_lobe: rotate(36), right_lobe: rotate(34), crown: move(0, 0.12, 0) },
  recoil: { mass: stretch(1.12, 0.88, 0.91), crown: rotate(-17, 0, 9) },
  fallen: { mass: stretch(1.23, 0.27, 1.25), crown: rotate(16, 0, 11) }

articulated :toad, %i[toad skin_miasma_toad], [
  [:body, :root, [0, 0.31, 0], "body"],
  [:head, :body, [0, 0.50, 0.27], "head"],
  [:left_eye, :head, [-0.33, 0.69, 0.38], /\Aeye(?:_stalk)?_0\z/],
  [:right_eye, :head, [0.33, 0.69, 0.38], /\Aeye(?:_stalk)?_1\z/],
  [:left_haunch, :body, [-0.38, 0.32, -0.19], "haunch_0"],
  [:right_haunch, :body, [0.38, 0.32, -0.19], "haunch_1"]
]
creature_motion :toad, pace: [175, 280, 420, 580],
  idle: { head: stretch(1.05, 1.12, 1.09), left_eye: rotate(0, 9), right_eye: rotate(0, -5) },
  alert: { head: rotate(-9), left_eye: rotate(-13, -13), right_eye: rotate(-12, -7) },
  windup: { body: move(0, -0.078, -0.11), left_haunch: rotate(-20), right_haunch: rotate(-22) },
  contact: { body: move(0, 0.25, 0.30), head: rotate(19), left_haunch: rotate(33), right_haunch: rotate(36) },
  settle: { body: move(0, -0.068, 0.10), head: rotate(-11), left_haunch: rotate(-12), right_haunch: rotate(-13) },
  charge: { head: stretch(1.15, 1.27, 1.24).merge(rotate(-22)), body: move(0, -0.04, -0.06) },
  release: { head: stretch(1.07, 0.78, 1.14).merge(rotate(23)), body: move(0, 0.03, 0.08) },
  recoil: { body: move(0, -0.05, -0.06), left_eye: rotate(24), right_eye: rotate(15) },
  fallen: { body: move(0, -0.07, 0).merge(rotate(6, 0, 48)), left_haunch: rotate(-38), right_haunch: rotate(24) }

# Leg roots and knees are independent. Small alternating stance changes carry
# through the cephalothorax, while the abdomen trails a pounce.
spider_joints = arachnid_joints
articulated :spider, %i[spider tarantula skin_holo_tarantula], spider_joints
creature_motion :spider, ranged: true, pace: [170, 265, 360, 540],
  idle: { abdomen: rotate(-7), leg_0_1: rotate(0, 6, -5), leg_1_2: rotate(0, -6, 6) },
  alert: { left_fang: rotate(0, -26), right_fang: rotate(0, 26), leg_0_3: rotate(0, 11, 29), leg_1_3: rotate(0, -11, -26) },
  windup: { body: move(0, -0.07, -0.10), left_fang: rotate(0, -34), right_fang: rotate(0, 34),
            leg_0_3: rotate(0, -8, 32), leg_1_3: rotate(0, 8, -32) },
  contact: { body: move(0, 0.11, 0.30).merge(rotate(13)), left_fang: rotate(0, 22), right_fang: rotate(0, -22),
             leg_0_3: rotate(0, 25, -8), leg_1_3: rotate(0, -25, 8) },
  settle: { abdomen: rotate(-15), body: move(0, -0.06, 0.13), leg_0_3_knee: rotate(0, 0, -26), leg_1_3_knee: rotate(0, 0, 26) },
  charge: { abdomen: rotate(28), body: rotate(-13), left_fang: rotate(0, -30), right_fang: rotate(0, 30) },
  release: { abdomen: rotate(-13), body: rotate(11), left_fang: rotate(0, 10), right_fang: rotate(0, -10) },
  recoil: { body: move(0, -0.045, -0.07), abdomen: rotate(-18, 14), leg_0_3: rotate(0, 16, 19) },
  fallen: { body: move(0, -0.085, 0).merge(rotate(0, 0, 174)), abdomen: rotate(-22) }.merge(
    spider_joints.select { |id, _, _, _| id.to_s.end_with?("_knee") }.to_h do |id, _, _, _|
      [id, rotate(0, 0, id.to_s.start_with?("leg_0") ? -63 : 63)]
    end)

phrase :tree, :evade, 385, {
  95 => { trunk: rotate(0, -12, 18), crown: rotate(6, 0, -21) },
  220 => { trunk: rotate(0, 4, -7), crown: rotate(0, 0, 13) },
  385 => { trunk: neutral, crown: neutral }
}, additive: true, layer: :evasion, mask: { trunk: 1, crown: 0.8 }, transition: 35

%i[badger mouse].each do |family|
  phrase family, :lob, 635, {
    190 => { body: rotate(-20, 22).merge(move(0, 0.10, -0.12)), right_front: rotate(-105, 0, 26) },
    300 => { body: rotate(16, -23).merge(move(0, 0.07, 0.13)), right_front: rotate(-54, -20, -15), head: rotate(11) },
    415 => { body: rotate(8, -15), right_front: rotate(-19), tail: rotate(0, 18) },
    635 => { body: neutral, right_front: neutral, head: neutral, tail: neutral }
  }, transition: 55
end

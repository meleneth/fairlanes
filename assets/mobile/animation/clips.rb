# frozen_string_literal: true

animation :humanoid_idle, skeleton: :humanoid, role: :idle, duration: 2400, loop: true, transition: 140 do
  marker :breath_cycle, 0
  marker :breath_peak, 600
  track :pelvis do
    keyframe 600, translation: [-0.025, 0.025, 0]
    keyframe 1200, translation: [0, 0.012, 0]
    keyframe 1800, translation: [0.025, 0.025, 0]
    keyframe 2400, translation: [0, 0, 0]
  end
  track :spine do
    keyframe 600, rotation: [-3, 0, -2], scale: [1.02, 1.018, 1.035]
    keyframe 1800, rotation: [-3, 0, 2], scale: [1.02, 1.018, 1.035]
    keyframe 2400, rotation: [0, 0, 0], scale: [1, 1, 1]
  end
  track :head do
    keyframe 750, rotation: [1, -5, 1]
    keyframe 1750, rotation: [2, 6, -1]
    keyframe 2400, rotation: [0, 0, 0]
  end
end

animation :humanoid_swing, skeleton: :humanoid, role: :attack, duration: 520, transition: 55 do
  track :spine do
    keyframe 145, rotation: [-5, 28, -5]
    keyframe 265, rotation: [10, -34, 6]
    keyframe 355, rotation: [8, -21, 5]
    keyframe 520, rotation: [0, 0, 0]
  end
  track :right_shoulder do
    keyframe 145, rotation: [-37, 10, 28]
    keyframe 265, rotation: [61, -40, -26]
    keyframe 355, rotation: [40, -22, -17]
    keyframe 520, rotation: [0, 0, 0]
  end
  track :right_elbow do
    keyframe 145, rotation: [-26, 0, 13]
    keyframe 265, rotation: [28, 0, -8]
    keyframe 520, rotation: [0, 0, 0]
  end
  track :right_hand do
    keyframe 145, rotation: [-20, 0, 0]
    keyframe 265, rotation: [26, -25, 8]
    keyframe 520, rotation: [0, 0, 0]
  end
  track :left_shoulder do
    keyframe 145, rotation: [24, 0, 8]
    keyframe 265, rotation: [-21, 0, 12]
    keyframe 520, rotation: [0, 0, 0]
  end
  marker :follow_through, 265
end

animation :humanoid_cast, skeleton: :humanoid, role: :cast, duration: 760, transition: 80 do
  track :spine do
    keyframe 300, rotation: [-11, 0, 0]
    keyframe 490, rotation: [7, 0, 0]
    keyframe 760, rotation: [0, 0, 0]
  end
  { left: -1, right: 1 }.each do |side, sign|
    track :"#{side}_shoulder" do
      keyframe 300, rotation: [42, 0, sign * 39]
      keyframe 490, rotation: [61, 0, -sign * 12]
      keyframe 760, rotation: [0, 0, 0]
    end
    track :"#{side}_elbow" do
      keyframe 300, rotation: [31, sign * 15, 0]
      keyframe 490, rotation: [10, 0, 0]
      keyframe 760, rotation: [0, 0, 0]
    end
  end
end

animation :humanoid_hit, skeleton: :humanoid, role: :hit, layer: :impact, additive: true,
          duration: 260, transition: 35, mask: { spine: 1, head: 0.8, left_shoulder: 0.45, right_shoulder: 0.45 } do
  marker :flinch_peak, 75
  track :spine do
    keyframe 75, rotation: [-14, 0, 8], translation: [0, 0, -0.08]
    keyframe 260, rotation: [0, 0, 0], translation: [0, 0, 0]
  end
  track :head do
    keyframe 75, rotation: [-17, 0, 0]
    keyframe 260, rotation: [0, 0, 0]
  end
  %i[left_shoulder right_shoulder].each do |joint|
    track joint do
      keyframe 75, rotation: [-14, 0, 0]
      keyframe 260, rotation: [0, 0, 0]
    end
  end
end

animation :humanoid_fall, skeleton: :humanoid, role: :death, duration: 580, transition: 65 do
  track :pelvis do
    keyframe 160, translation: [0, -0.15, 0.05], rotation: [14, 0, -4]
    keyframe 410, translation: [0, -0.28, -0.22], rotation: [-75, 0, 7]
    keyframe 580, translation: [0, -0.30, -0.26], rotation: [-87, 0, 5]
  end
  track :spine do
    keyframe 160, rotation: [21, 0, 0]
    keyframe 580, rotation: [0, 0, 0]
  end
  %i[left_knee right_knee].each do |joint|
    track joint do
      keyframe 200, rotation: [25, 0, 0]
      keyframe 580, rotation: [4, 0, 0]
    end
  end
end

animation :quadruped_idle, skeleton: :quadruped, role: :idle, duration: 2300, loop: true, transition: 120 do
  track :body do
    keyframe 900, scale: [1.028, 1.043, 1.019], translation: [0, 0.018, 0]
    keyframe 2300, scale: [1, 1, 1], translation: [0, 0, 0]
  end
  track :head do
    keyframe 600, rotation: [4, -8, 0]
    keyframe 1550, rotation: [0, 8, 2]
    keyframe 2300, rotation: [0, 0, 0]
  end
  track :tail do
    keyframe 560, rotation: [-8, -26, 0]
    keyframe 1700, rotation: [-8, 26, 0]
    keyframe 2300, rotation: [0, 0, 0]
  end
end

animation :quadruped_lunge, skeleton: :quadruped, role: :attack, duration: 490, transition: 50 do
  track :body do
    keyframe 130, translation: [0, -0.08, -0.12], rotation: [12, 0, 0]
    keyframe 250, translation: [0, 0.12, 0.34], rotation: [-11, 0, 0]
    keyframe 360, translation: [0, 0, 0.20], rotation: [8, 0, 0]
    keyframe 490, translation: [0, 0, 0], rotation: [0, 0, 0]
  end
  track :neck do
    keyframe 130, rotation: [14, 0, 0]
    keyframe 240, rotation: [-24, 0, 0]
    keyframe 340, rotation: [11, 0, 0]
    keyframe 490, rotation: [0, 0, 0]
  end
  track :jaw do
    keyframe 190, rotation: [25, 0, 0]
    keyframe 285, rotation: [0, 0, 0]
  end
  %i[left_front_leg right_front_leg].each do |joint|
    track joint do
      keyframe 125, rotation: [-24, 0, 0]
      keyframe 250, rotation: [30, 0, 0]
      keyframe 490, rotation: [0, 0, 0]
    end
  end
end

animation :quadruped_howl, skeleton: :quadruped, role: :cast, duration: 630, transition: 70 do
  track :neck do
    keyframe 270, rotation: [-33, 0, 0]
    keyframe 420, rotation: [-31, 0, 0]
    keyframe 630, rotation: [0, 0, 0]
  end
  track :jaw do
    keyframe 270, rotation: [22, 0, 0]
    keyframe 420, rotation: [19, 0, 0]
    keyframe 630, rotation: [0, 0, 0]
  end
end

animation :quadruped_hit, skeleton: :quadruped, role: :hit, layer: :impact, additive: true,
          duration: 240, transition: 25, mask: { body: 0.6, neck: 1, tail: 0.8 } do
  track :body do
    keyframe 60, translation: [0, -0.035, -0.06]
    keyframe 240, translation: [0, 0, 0]
  end
  track :neck do
    keyframe 60, rotation: [-14, 17, 0]
    keyframe 240, rotation: [0, 0, 0]
  end
  track :tail do
    keyframe 60, rotation: [19, 0, 0]
    keyframe 240, rotation: [0, 0, 0]
  end
end

animation :quadruped_fall, skeleton: :quadruped, role: :death, duration: 530, transition: 50 do
  track :body do
    keyframe 180, translation: [0, -0.18, 0.04], rotation: [13, 0, 17]
    keyframe 410, translation: [-0.06, -0.26, 0.04], rotation: [5, 0, 85]
    keyframe 530, translation: [-0.06, -0.26, 0.04], rotation: [5, 0, 89]
  end
  track :neck do
    keyframe 200, rotation: [18, 0, 0]
    keyframe 530, rotation: [8, 0, -8]
  end
  %i[left_front_leg right_front_leg left_rear_leg right_rear_leg].each do |joint|
    track joint do
      keyframe 160, rotation: [24, 0, 0]
      keyframe 530, rotation: [15, 0, 0]
    end
  end
end

phrase :humanoid, :alert, 3100, {
  560 => { pelvis: move(-0.035, -0.025, 0), head: rotate(-6, -11), left_elbow: rotate(23) },
  1270 => { pelvis: move(-0.015, 0.013, 0), head: rotate(-4, 15), left_elbow: rotate(13) },
  2210 => { head: rotate(2, 4), left_elbow: rotate(7) },
  3100 => { pelvis: neutral, head: neutral, left_elbow: neutral }
}, loop: true, transition: 130

# The grip lives in the socket throughout each windup and release.
{
  punch: [440, { pelvis: move(0, -0.04, -0.11), spine: rotate(-8, 22), right_elbow: rotate(49), right_shoulder: rotate(26, 0, 19) },
               { pelvis: move(0, 0.02, 0.17), spine: rotate(11, -23), right_elbow: rotate(8), right_shoulder: rotate(-74, -10, -19) }],
  axe: [690, { pelvis: move(0, -0.07, -0.06), spine: rotate(-17, 20), right_elbow: rotate(33), right_shoulder: rotate(-124, 16, 18) },
             { pelvis: move(0, -0.12, 0.18), spine: rotate(22, -16), right_elbow: rotate(19), right_shoulder: rotate(18, -24, -19) }],
  staff: [570, { spine: rotate(-6, 32), right_shoulder: rotate(-31, 12, 28), right_hand: rotate(0, 0, 56) },
               { spine: rotate(9, -32), right_shoulder: rotate(-64, -22, -20), right_hand: rotate(20, 0, 28) }],
  ranged: [620, { spine: rotate(-5, 15), right_shoulder: rotate(-42, -17, -12), right_elbow: rotate(-34) },
                 { spine: rotate(9, -9), right_shoulder: rotate(-84, -13, -15), right_elbow: rotate(-7), right_hand: rotate(14) }],
  bow: [695, { spine: rotate(0, -16), right_shoulder: rotate(-81, -21), left_shoulder: rotate(-54, 36), left_elbow: rotate(-48) },
              { spine: rotate(-5, -11), right_shoulder: rotate(-85, -22), left_shoulder: rotate(-73, -14), left_elbow: rotate(-51) }]
}.each do |action, (length, ready, contact)|
  phrase :humanoid, action, length, {
    length * 37 / 100 => ready, length * 54 / 100 => contact,
    length => ready.merge(contact).transform_values { neutral }
  }, transition: 55
end

guard = { pelvis: move(0, -0.11, -0.045), spine: rotate(13, 18), head: rotate(-8),
          left_shoulder: rotate(-53, 18, -19), left_elbow: rotate(-31), right_elbow: rotate(-21) }
phrase :humanoid, :guard, 670, { 145 => guard, 475 => guard, 670 => guard.transform_values { neutral } }, transition: 50

phrase :humanoid, :support, 895, {
  291 => { spine: rotate(9), head: rotate(12), left_shoulder: rotate(-32, 15), right_shoulder: rotate(-33, -14),
           left_elbow: rotate(-57), right_elbow: rotate(-56) },
  510 => { spine: rotate(-11), head: rotate(-10), left_shoulder: rotate(-74, 0, -32), right_shoulder: rotate(-77, 0, 34),
           left_elbow: rotate(-11), right_elbow: rotate(-13) },
  895 => %i[spine head left_shoulder right_shoulder left_elbow right_elbow].to_h { |joint| [joint, neutral] }
}, transition: 60

phrase :humanoid, :observe, 370, {
  108 => { spine: rotate(8), head: rotate(-8, 16) },
  232 => { head: rotate(-7, -14) },
  370 => { spine: neutral, head: neutral }
}, transition: 55

phrase :humanoid, :evade, 375, {
  72 => { pelvis: move(0.20, -0.075, -0.06), spine: rotate(9, 8, -18), right_knee: rotate(29), left_knee: rotate(17) },
  150 => { pelvis: move(0.11, -0.04, 0), spine: rotate(-5, -6, 8), right_knee: rotate(17), left_knee: rotate(12) },
  375 => { pelvis: neutral, spine: neutral, right_knee: neutral, left_knee: neutral }
}, layer: :evasion, additive: true, mask: { pelvis: 1, spine: 0.75, right_knee: 1, left_knee: 0.8 }, transition: 28

phrase :humanoid, :revive, 920, {
  0 => { pelvis: move(0, -0.30, -0.26).merge(rotate(-87, 0, 5)), left_knee: rotate(4), right_knee: rotate(4) },
  260 => { pelvis: move(0, -0.27, -0.12).merge(rotate(-37)), spine: rotate(22), left_knee: rotate(35), right_knee: rotate(28) },
  500 => { pelvis: move(0, -0.19, 0.03).merge(rotate(17)), spine: rotate(20), left_knee: rotate(22), right_knee: rotate(24) },
  733 => { pelvis: move(0, 0.04, 0).merge(rotate(-7)), spine: rotate(-12), left_knee: rotate(9), right_knee: rotate(8) },
  920 => { pelvis: neutral, spine: neutral, left_knee: neutral, right_knee: neutral }
}, transition: 75

phrase :humanoid, :victory, 930, {
  243 => { pelvis: move(0, -0.08, 0), spine: rotate(11), right_shoulder: rotate(-43, -10, 15) },
  380 => { pelvis: move(0, 0.15, 0), spine: rotate(-9), right_shoulder: rotate(-146, -7, 14), head: rotate(-16) },
  545 => { pelvis: move(0, -0.065, 0), spine: rotate(6), right_shoulder: rotate(-112, 9, 18), head: rotate(5) },
  930 => { pelvis: neutral, spine: neutral, right_shoulder: neutral, head: neutral }
}, transition: 65

phrase :humanoid, :level_up, 720, {
  192 => { head: rotate(-16), left_shoulder: rotate(-42, 0, -29), right_shoulder: rotate(-43, 0, 30) },
  375 => { head: rotate(-10), left_shoulder: rotate(-59, 0, -35), right_shoulder: rotate(-62, 0, 37) },
  720 => { head: neutral, left_shoulder: neutral, right_shoulder: neutral }
}, additive: true, layer: :milestone, mask: { head: 0.70, left_shoulder: 0.67, right_shoulder: 0.67 }, transition: 100

phrase :quadruped, :alert, 2750, {
  660 => { neck: rotate(13, -18), head: rotate(14, -10), tail: rotate(-14, 20) },
  1040 => { neck: rotate(15, 15), head: rotate(18, 7), tail: rotate(0, -17) },
  1550 => { neck: rotate(-5, 19), head: rotate(-5, -9) },
  2750 => { neck: neutral, head: neutral, tail: neutral }
}, loop: true, transition: 120
phrase :quadruped, :claw, 500, {
  150 => { body: move(-0.085, -0.06, -0.08).merge(rotate(-8, 13, -12)), right_front_leg: rotate(-49, 0, 22) },
  245 => { body: move(0.065, 0.07, 0.27).merge(rotate(13, -15, 12)), right_front_leg: rotate(-67, -19, -16), neck: rotate(19) },
  365 => { body: move(0.03, -0.043, 0.09), right_front_paw: rotate(21), tail: rotate(0, 22) },
  500 => { body: neutral, right_front_leg: neutral, right_front_paw: neutral, neck: neutral, tail: neutral }
}, transition: 50
phrase :quadruped, :ranged, 520, {
  182 => { body: move(0, -0.07, -0.03), neck: rotate(-12), jaw: rotate(19) },
  253 => { body: move(0, -0.035, -0.13), neck: rotate(18), jaw: rotate(29) },
  342 => { neck: rotate(8), jaw: rotate(16) },
  520 => { body: neutral, neck: neutral, jaw: neutral }
}, transition: 46

phrase :quadruped, :evade, 395, {
  78 => { body: move(0.19, -0.065, -0.05).merge(rotate(0, 15, -10)), neck: rotate(0, -12), tail: rotate(0, -24) },
  176 => { body: move(0.10, 0.02, -0.085), tail: rotate(0, 20) },
  395 => { body: neutral, neck: neutral, tail: neutral }
}, additive: true, layer: :evasion, mask: { body: 1, neck: 0.7, tail: 0.8 }, transition: 27

# Taking the first step of a retreat is visible even when the flee roll fails.
# Successful departures still remove the actor on the committed game event.
%i[humanoid cat hare mouse squirrel meerkat bat moth dragonfly reptile].each do |family|
  body = { humanoid: :pelvis }.fetch(family, :body)
  distance = %i[bat moth dragonfly].include?(family) ? 0.30 : 0.20
  phrase family, :flee, 485, {
    117 => { body => move(0, -0.055, 0.04).merge(rotate(6, 25)) },
    242 => { body => move(distance, 0.08, -0.13).merge(rotate(-9, 89, 11)) },
    352 => { body => move(distance * 0.60, 0.015, -0.05).merge(rotate(0, 41)) },
    485 => { body => neutral }
  }, transition: 45
end

# The selection system can put an actor into Observe when every equipped
# action is blocked. Keep the motion small and pivot from the sensory anatomy.
{
  mouse: :head, hare: :head, cat: :head, badger: :head, squirrel: :head,
  tree: :head, gel: :crown, toad: :head, spider: :body, quadruped: :head,
  boar: :neck, stag: :neck, bison: :neck, meerkat: :head, dragonfly: :head,
  mosquito: :head, snail: :head, bat: :head, moth: :head, drake: :head, raptor: :head,
  scorpion: :body, construct: :head, upright: :head, fungus: :cap, reptile: :head,
  wisp: :core, anomaly: :core, swimmer: :head, kraken: :mantle,
  beetle: :head, orchid: :bloom, dummy: :head
}.each do |family, joint|
  phrase family, :observe, 480, {
    120 => { joint => rotate(-7, -10) },
    286 => { joint => rotate(-4, 12) },
    480 => { joint => neutral }
  }, transition: 45
end

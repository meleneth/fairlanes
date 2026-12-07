# frozen_string_literal: true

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

phrase :humanoid, :flee, 485, {
    117 => { pelvis: move(0, -0.055, 0.04).merge(rotate(6, 25)) },
    242 => { pelvis: move(0.20, 0.08, -0.13).merge(rotate(-9, 89, 11)) },
    352 => { pelvis: move(0.20 * 0.60, 0.015, -0.05).merge(rotate(0, 41)) },
    485 => { pelvis: neutral }
  }, transition: 45

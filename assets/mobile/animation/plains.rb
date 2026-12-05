# frozen_string_literal: true

# Hoofed creatures brace through the front legs and drive from the rear.
# Boar digs and lifts its tusks, stag arcs its antlers, bison leans into a shove.
{ boar: [0.38, 0.42, 255, 34, 0.37], stag: [0.27, 0.40, 200, 15, 0.28],
  bison: [0.48, 0.46, 315, 25, 0.42] }.each do |family, (width, depth, wind, dip, reach)|
  models = family == :bison ? %i[bison shield_bison] : [family]
  joints = [
    [:body, :root, [0, 0.81, 0], /\A(body|hump|back_plate)\z/],
    [:neck, :body, [0, 0.95, 0.34], /\A(head|muzzle|nose|brow_plate|(?:tusk|horn|eye|antler_\w+)_\d)\z/],
    [:tail, :body, [0, 0.79, -0.65], "tail"],
    [:left_ear, :neck, [-0.22, 1.24, 0.54], "ear_0"],
    [:right_ear, :neck, [0.22, 1.24, 0.54], "ear_1"]
  ]
  [-1, 1].each_with_index do |side, i|
    [-1, 1].each_with_index do |rank, j|
      leg = :"leg_#{i}_#{j}"
      joints << [leg, :body, [side * width, 0.74, rank * depth], leg.to_s]
      joints << [:"hoof_#{i}_#{j}", leg, [side * width, 0.16, rank * depth], "hoof_#{i}_#{j}"]
    end
  end
  articulated family, models, joints
  arc = family == :stag ? 34 : 5
  creature_motion family, pace: [wind, wind + 115, wind + 235, wind + 490],
    idle: { body: move(0, 0.023, 0), neck: rotate(5, 3), tail: rotate(0, -13) },
    alert: { neck: rotate(11, 13), left_ear: rotate(-12, -22), right_ear: rotate(4, 12), leg_1_1: rotate(-16) },
    windup: { body: move(0, -0.11, -0.14).merge(rotate(8)), neck: rotate(dip, arc),
              leg_0_1: rotate(-18), leg_1_1: rotate(-12), leg_0_0: rotate(15), leg_1_0: rotate(17) },
    contact: { body: move(0, 0.02, reach).merge(rotate(-8, -arc / 3)),
               neck: rotate(family == :bison ? 13 : -22, -arc),
               leg_0_1: rotate(-37), leg_1_1: rotate(-28), leg_0_0: rotate(28), leg_1_0: rotate(25) },
    settle: { body: move(0, -0.06, reach / 2), neck: rotate(12, -arc / 2),
              leg_0_1: rotate(9), leg_1_1: rotate(7), tail: rotate(-21, 14) },
    charge: { body: move(0, -0.12, -0.04), neck: rotate(20), leg_0_1: rotate(-19), leg_1_1: rotate(-19) },
    release: { body: move(0, 0.025, 0.10), neck: rotate(-19), tail: rotate(-12) },
    recoil: { body: move(0, -0.035, -0.07), neck: rotate(-12, 13), tail: rotate(0, 25) },
    fallen: { body: move(-0.07, -0.36, 0.02).merge(rotate(8, 0, 89)), neck: rotate(23),
              leg_0_1: rotate(36), leg_1_1: rotate(50), leg_0_0: rotate(-26), leg_1_0: rotate(-33) }
  brace = { body: move(0, -0.09, 0.03), neck: rotate(22), leg_0_1: rotate(-12), leg_1_1: rotate(-12) }
  phrase family, :guard, 650, { 200 => brace, 486 => brace, 650 => brace.transform_values { neutral } }, transition: 50
end

articulated :meerkat, [:meerkat], [
  [:body, :root, [0, 0.31, 0], "body"],
  [:head, :body, [0, 1.00, 0.07], /\A(head|muzzle|nose|ear_\d|eye(?:_patch)?_\d)\z/],
  [:left_arm, :body, [-0.22, 0.96, 0.10], "arm_0"],
  [:right_arm, :body, [0.22, 0.96, 0.10], "arm_1"],
  [:left_paw, :body, [-0.16, 0.21, 0.14], "paw_0"],
  [:right_paw, :body, [0.16, 0.21, 0.14], "paw_1"],
  [:tail, :body, [0, 0.28, -0.21], "tail_0"],
  [:tail_tip, :tail, [0, 0.22, -0.43], /\Atail_[12]\z/]
]
creature_motion :meerkat, pace: [150, 248, 340, 540],
  idle: { body: stretch(0.99, 1.05, 0.98), head: rotate(-5, 16), tail: rotate(0, -14) },
  alert: { body: stretch(0.95, 1.13, 0.92), head: rotate(-12, -26), right_arm: rotate(-17) },
  windup: { body: rotate(-14, 17), right_arm: rotate(-38, 0, 27), tail: rotate(15) },
  contact: { body: move(0, 0.11, 0.23).merge(rotate(22, -15)), right_arm: rotate(83), left_paw: rotate(-23) },
  settle: { body: move(0, -0.06, 0.08), tail: rotate(-19, 13), tail_tip: rotate(24, -15) },
  charge: { head: rotate(-19), left_arm: rotate(38), right_arm: rotate(41) },
  release: { head: rotate(17), body: move(0, 0.045, -0.08), left_arm: rotate(25), right_arm: rotate(29) },
  recoil: { body: rotate(-13, 4, 11), head: rotate(10, 12), tail: rotate(0, -32) },
  fallen: { body: move(-0.04, -0.07, 0.02).merge(rotate(-7, 0, 86)), tail: rotate(17, 22), right_arm: rotate(-15) }

phrase :meerkat, :ranged, 580, {
  185 => { head: rotate(-19), body: rotate(-8), left_arm: rotate(24), right_arm: rotate(25) },
  255 => { head: rotate(24), body: move(0, 0.045, -0.12), tail: rotate(-16) },
  347 => { head: rotate(-6), body: rotate(6), tail: rotate(10) },
  580 => %i[head body left_arm right_arm tail].to_h { |joint| [joint, neutral] }
}, transition: 50

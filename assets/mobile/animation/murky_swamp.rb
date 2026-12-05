# frozen_string_literal: true

# Rapid opposing wing strokes hold the insects in the air. The dragonfly's
# abdomen follows turns as a chain and the mosquito aims its proboscis.
%i[dragonfly mosquito].each do |family|
  dragonfly = family == :dragonfly
  models = dragonfly ? %i[dragonfly_cutter carrion_dragonfly] : [:mosquito_choir]
  joints = [
    [:body, :root, [0, 1.02, 0.1], /\A(body|thorax|leg_\d_\d)\z/],
    [:head, :body, [0, 1.08, 0.36], /\A(head|eye_\d|beak|mandible_\d)\z/]
  ]
  [-1, 1].each_with_index do |sign, i|
    joints << [:"wing_#{i}", :body, [sign * 0.19, 1.10, 0.08], /\A(?:fore)?wing_#{i}\z/]
    if dragonfly
      joints << [:"hind_#{i}", :body, [sign * 0.16, 1.05, -0.16], "hindwing_#{i}"]
    end
  end
  if dragonfly
    4.times do |i|
      joints << [:"abdomen_#{i}", i.zero? ? :body : :"abdomen_#{i - 1}", [0, 0.99, -0.10 - i * 0.23], "abdomen_#{i}"]
    end
  end
  articulated family, models, joints
  bank = dragonfly ? 23 : 9
  ripple = dragonfly ? { abdomen_0: rotate(-14, 10), abdomen_2: rotate(20, -15) } : {}
  wide = { wing_0: rotate(0, 6, 33), wing_1: rotate(0, -6, -33) }
  fold = { wing_0: rotate(0, -29, -47), wing_1: rotate(0, 29, 47) }
  creature_motion family, pace: [135, 218, 330, 520],
    idle: { body: move(0, 0.038, 0), head: rotate(3) },
    alert: { body: move(0, 0.065, -0.03).merge(rotate(3, 8, bank)), head: rotate(-5, -10) }.merge(ripple),
    windup: { body: move(-0.08, 0.12, -0.13).merge(rotate(-10, 13, bank)), head: rotate(-18) }.merge(wide),
    contact: { body: move(0.06, -0.065, 0.39).merge(rotate(21, -16, -bank)), head: rotate(14) }.merge(fold),
    settle: { body: move(0.06, 0.04, 0.17), head: rotate(-11) }.merge(ripple),
    charge: { body: move(0, 0.10, -0.035), head: rotate(-18) }.merge(wide),
    release: { body: move(0, -0.08, 0.14), head: rotate(22) }.merge(ripple),
    recoil: { body: rotate(-17, 9, -14), head: rotate(-9) },
    fallen: { body: move(0, -0.78, 0).merge(rotate(11, 0, 79)), head: rotate(11) }.merge(fold)

  # The small stroke continues through base actions. Death clears this layer.
  period = dragonfly ? 130 : 92
  stroke = { wing_0: rotate(0, 9, 36), wing_1: rotate(0, -9, -36) }
  return_stroke = { wing_0: rotate(0, -6, -29), wing_1: rotate(0, 6, 29) }
  if dragonfly
    stroke.merge!(hind_0: rotate(0, -10, -23), hind_1: rotate(0, 10, 23))
    return_stroke.merge!(hind_0: rotate(0, 6, 27), hind_1: rotate(0, -6, -27))
  end
  phrase family, :flight, period, { 0 => stroke, period / 2 => return_stroke, period => stroke },
         additive: true, loop: true, layer: :flight, mask: stroke.transform_values { 0.82 }, transition: 95

  phrase family, :ranged, 480, {
    145 => { body: move(0, 0.06, -0.04), head: rotate(-17) },
    215 => { body: move(0, -0.025, -0.105), head: rotate(23).merge(move(0, 0, 0.08)) },
    480 => { body: neutral, head: neutral }
  }, transition: 45
end

articulated :snail, %i[snail lantern_snail], [
  [:foot, :root, [0, 0.18, 0], "foot"],
  [:shell, :foot, [0, 0.35, -0.18], /\A(shell|shell_ridge|lantern)\z/],
  [:head, :foot, [0, 0.31, 0.49], "head"],
  [:left_stalk, :head, [-0.19, 0.46, 0.60], /\A(stalk|eye)_0\z/],
  [:right_stalk, :head, [0.19, 0.46, 0.60], /\A(stalk|eye)_1\z/]
]
creature_motion :snail, pace: [310, 488, 650, 920],
  idle: { head: move(0, 0.02, 0.09), left_stalk: rotate(0, 0, 11), right_stalk: rotate(0, 0, -7) },
  alert: { head: rotate(-12, 13), left_stalk: rotate(-11, 0, -19), right_stalk: rotate(16, 0, 14) },
  windup: { foot: stretch(1.10, 0.87, 0.80), shell: rotate(-17), head: move(0, -0.09, -0.23) },
  contact: { foot: stretch(1.04, 0.83, 1.24), shell: rotate(14), head: move(0, -0.04, 0.21) },
  settle: { foot: stretch(1.07, 0.91, 1.10), shell: rotate(-7), left_stalk: rotate(25), right_stalk: rotate(19) },
  charge: { head: move(0, 0.10, 0.08), shell: rotate(-9), left_stalk: rotate(-21), right_stalk: rotate(-23) },
  release: { head: move(0, 0.16, 0.18), shell: rotate(7), left_stalk: rotate(10), right_stalk: rotate(12) },
  recoil: { shell: rotate(-9, 0, 13), head: move(0, -0.04, -0.10), left_stalk: rotate(17), right_stalk: rotate(24) },
  fallen: { foot: stretch(1.08, 0.67, 1.11), shell: rotate(0, 0, 66), head: move(0, -0.135, -0.27) }

tucked = { head: move(0, -0.16, -0.48).merge(stretch(0.82, 0.74, 0.80)), shell: rotate(12),
           left_stalk: rotate(72), right_stalk: rotate(68), foot: stretch(1.07, 0.80, 0.88) }
phrase :snail, :guard, 790, { 237 => tucked, 560 => tucked, 790 => tucked.transform_values { neutral } }, transition: 60
phrase :snail, :support, 1040, {
  360 => { shell: rotate(-17), head: move(0, 0.11, 0.14), left_stalk: rotate(-12, 0, -23), right_stalk: rotate(-12, 0, 23) },
  640 => { shell: rotate(-12), head: move(0, 0.09, 0.18), left_stalk: rotate(0, 0, -16), right_stalk: rotate(0, 0, 16) },
  1040 => { shell: neutral, head: neutral, left_stalk: neutral, right_stalk: neutral }
}, transition: 65

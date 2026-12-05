# frozen_string_literal: true

# Bats fold into a bite, moths billow into a wake, and drakes plant their feet
# and throw the neck into the breath. The same wing mesh does not dictate gait.
{ bat: %i[bat skin_cache_bat], moth: [:moth], drake: [:drake],
  raptor: %i[owlshade mine_canary_revenant smoke_crow] }.each do |family, models|
  flyer = family != :drake
  joints = [
    [:body, :root, [0, 0.95, 0], /\Abody\z/],
    [:head, :body, [0, 1.15, 0.22], /\A(head|eye_\d|horn_\d|ear_\d|tuft_\d|disc_\d|crest)\z/],
    [:jaw, :head, [0, 1.10, 0.37], /\A(muzzle|beak|fang_\d)\z/],
    [:tail, :body, [0, 0.86, -0.36], /\Atail(?:_0)?\z/],
    [:tail_tip, :tail, [0, 0.79, -0.67], /\Atail_[12]\z/]
  ]
  [-1, 1].each_with_index do |side, i|
    joints << [:"wing_#{i}", :body, [side * 0.28, 1.08, -0.09], "wing_#{i}"]
    joints << [:"hind_#{i}", :body, [side * 0.24, 0.81, -0.12], "hindwing_#{i}"]
    joints << [:"foot_#{i}", :body, [side * 0.18, 0.70, 0.09], /\A(foot|talon)_#{i}\z/]
  end
  articulated family, models, joints
  wind, pitch, reach, stroke = {
    bat: [150, 30, 0.31, 42], moth: [227, 12, 0.18, 29], drake: [280, 16, 0.36, 34],
    raptor: [188, 24, 0.34, 50]
  }.fetch(family)
  folded = { wing_0: rotate(0, -38, -41), wing_1: rotate(0, 38, 41) }
  flared = { wing_0: rotate(0, 16, stroke), wing_1: rotate(0, -16, -stroke) }
  creature_motion family, ranged: family == :bat, support: family == :raptor, pace: [wind, wind + 123, wind + 229, wind + 449],
    idle: { body: move(0, flyer ? 0.075 : 0.02, 0), head: rotate(-4, 9), tail: rotate(0, -7) },
    alert: { body: rotate(-6, 4, 12), head: rotate(-5, -19), tail_tip: rotate(0, 19) }.merge(flared),
    windup: { body: move(0, 0.10, -0.14).merge(rotate(-pitch / 2)), jaw: rotate(25), head: rotate(-9) }.merge(flared),
    contact: { body: move(0, flyer ? -0.17 : 0.03, reach).merge(rotate(pitch)), jaw: rotate(-7),
               foot_0: rotate(-33), foot_1: rotate(-26) }.merge(folded),
    settle: { body: move(0, -0.03, 0.12), tail: rotate(-23), tail_tip: rotate(15) }.merge(flared),
    charge: { body: move(0, flyer ? 0.17 : -0.07, -0.07).merge(rotate(-19)), head: rotate(-20), jaw: rotate(23) }.merge(flared),
    release: { body: move(0, flyer ? -0.055 : 0.015, 0.14), head: rotate(25), jaw: rotate(35),
               hind_0: rotate(0, -12, -29), hind_1: rotate(0, 12, 29) },
    recoil: { body: rotate(-12, 6, -16), head: rotate(-16), wing_0: rotate(0, 0, 14) },
    fallen: { body: move(0, flyer ? -0.66 : -0.44, 0).merge(rotate(12, 0, 71)),
              head: rotate(17), foot_0: rotate(15), foot_1: rotate(16) }.merge(folded)
  if flyer
    period = { bat: 280, moth: 410, raptor: 485 }.fetch(family)
    downstroke = { wing_0: rotate(0, 0, -stroke), wing_1: rotate(0, 0, stroke),
                   hind_0: rotate(0, 0, -stroke / 2), hind_1: rotate(0, 0, stroke / 2) }
    upstroke = downstroke.transform_values { |value| rotate(0, 0, -value.fetch(:rotation).last) }
    phrase family, :flight, period, { 0 => upstroke, period * 2 / 5 => downstroke, period => upstroke },
           additive: true, loop: true, layer: :flight, mask: upstroke.transform_values { 0.65 }, transition: 110
  end
end

# Scorpions carry the tail above a low, stable abdomen. The pinch leads a
# bump, the stinger leads venom, and the carapace settles into a burrow.
scorpion_joints = arachnid_joints.reject { |joint, _, _, _| %i[left_fang right_fang].include?(joint) }
[-1, 1].each_with_index do |side, i|
  scorpion_joints << [:"claw_#{i}", :body, [side * 0.27, 0.40, 0.43], "claw_arm_#{i}"]
  scorpion_joints << [:"pincer_#{i}", :"claw_#{i}", [side * 0.48, 0.40, 0.69], "pincer_#{i}"]
end
[[0,0.51,-0.51], [0,0.64,-0.74], [0,0.88,-0.81], [0,1.15,-0.72]].each_with_index do |pivot, i|
  scorpion_joints << [:"tail_#{i}", i.zero? ? :abdomen : :"tail_#{i - 1}", pivot, "tail_segment_#{i}"]
end
scorpion_joints << [:stinger, :tail_3, [0, 1.32, -0.55], "stinger"]
articulated :scorpion, %i[blind_scorpion scorpion glass_scorpion], scorpion_joints
creature_motion :scorpion, pace: [190, 302, 395, 575],
  idle: { tail_1: rotate(4, 7), tail_3: rotate(6, -9), pincer_0: rotate(0, -8), pincer_1: rotate(0, 7) },
  alert: { tail_0: rotate(-13, -14), tail_2: rotate(17, 13), claw_0: rotate(-8, -23), claw_1: rotate(-7, 19) },
  windup: { body: move(0, -0.04, -0.10), claw_0: rotate(-11, -35), claw_1: rotate(-13, 35), tail_1: rotate(-10) },
  contact: { body: move(0, 0.03, 0.22), claw_0: rotate(8, 18), claw_1: rotate(9, -18),
             pincer_0: rotate(0, 19), pincer_1: rotate(0, -21) },
  settle: { body: move(0, -0.01, 0.10), pincer_0: rotate(0, -17), pincer_1: rotate(0, 15), tail_2: rotate(14) },
  charge: { body: move(0, -0.065, -0.035), tail_0: rotate(-19), tail_1: rotate(-24), tail_2: rotate(14), stinger: rotate(-20) },
  release: { tail_0: rotate(33), tail_1: rotate(36), tail_2: rotate(32), tail_3: rotate(29), stinger: rotate(36) },
  recoil: { body: move(0, -0.04, -0.06), tail_0: rotate(-14, -11), tail_3: rotate(24, 15), claw_0: rotate(0, -15) },
  fallen: { body: move(0, -0.10, 0).merge(rotate(3, 0, 48)), tail_0: rotate(-41), tail_1: rotate(-38),
            tail_2: rotate(27), claw_0: rotate(0, -38), claw_1: rotate(0, 35) }

burrow = { body: move(0, -0.16, 0), tail_0: rotate(-27), tail_1: rotate(18), claw_0: rotate(20), claw_1: rotate(18) }
phrase :scorpion, :guard, 660, {
  137 => { claw_0: rotate(-18, 18), claw_1: rotate(-12, -17), body: rotate(-10) },
  269 => burrow, 460 => burrow, 660 => burrow.transform_values { neutral }
}, transition: 55
phrase :scorpion, :ranged, 565, {
  211 => { tail_0: rotate(-21), tail_1: rotate(-27), tail_2: rotate(-13), stinger: rotate(-27) },
  276 => { tail_0: rotate(37), tail_1: rotate(38), tail_2: rotate(32), stinger: rotate(41) },
  390 => { tail_0: rotate(22), tail_1: rotate(16), tail_2: rotate(-12), stinger: rotate(12) },
  565 => { tail_0: neutral, tail_1: neutral, tail_2: neutral, stinger: neutral }
}, transition: 47

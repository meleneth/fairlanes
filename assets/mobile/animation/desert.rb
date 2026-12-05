# frozen_string_literal: true

# The larger desert tarantula waits low before lifting both front pairs.
# Web throws hinge the abdomen and pull it away from the target.
phrase :spider, :tarantula_pounce, 730, {
  235 => { body: move(0, -0.09, -0.14), abdomen: rotate(12),
           leg_0_3: rotate(0, 18, 42), leg_1_3: rotate(0, -18, -42),
           leg_0_2: rotate(0, 9, 24), leg_1_2: rotate(0, -9, -24) },
  351 => { body: move(0, 0.09, 0.35).merge(rotate(19)), abdomen: rotate(-23),
           leg_0_3: rotate(0, 22, 11), leg_1_3: rotate(0, -22, -9),
           leg_0_2: rotate(0, 14, 7), leg_1_2: rotate(0, -14, -7),
           left_fang: rotate(0, 27), right_fang: rotate(0, -26) },
  467 => { body: move(0, -0.065, 0.17), abdomen: rotate(13),
           leg_0_3_knee: rotate(0, 0, -32), leg_1_3_knee: rotate(0, 0, 31) },
  730 => %i[body abdomen leg_0_3 leg_1_3 leg_0_2 leg_1_2 left_fang right_fang leg_0_3_knee leg_1_3_knee]
         .to_h { |joint| [joint, neutral] }
}, transition: 55
phrase :spider, :web, 640, {
  215 => { body: rotate(-14), abdomen: rotate(33), leg_0_0: rotate(0, -11, 15), leg_1_0: rotate(0, 11, -15) },
  308 => { body: move(0, -0.055, -0.13).merge(rotate(7)), abdomen: rotate(-24) },
  415 => { body: move(0, -0.03, -0.10), abdomen: rotate(7) },
  640 => { body: neutral, abdomen: neutral, leg_0_0: neutral, leg_1_0: neutral }
}, transition: 48

# A desert hare scatters dust with its back feet. Its ears lag the kick.
phrase :hare, :dust_kick, 530, {
  165 => { body: rotate(0, 35, 8).merge(move(0, -0.08, -0.03)), left_hind: rotate(-32), right_hind: rotate(-25) },
  255 => { body: rotate(-12, 69, 5).merge(move(0, 0.07, 0.06)), left_hind: rotate(48), right_hind: rotate(41),
           left_ear: rotate(19, -20), right_ear: rotate(25, -18) },
  371 => { body: rotate(9, 23), left_hind: rotate(-14), right_hind: rotate(-11), left_ear: rotate(-16), right_ear: rotate(-19) },
  530 => { body: neutral, left_hind: neutral, right_hind: neutral, left_ear: neutral, right_ear: neutral }
}, transition: 46

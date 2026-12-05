# frozen_string_literal: true

skeleton :humanoid do
  bone :root
  bone :pelvis, parent: :root, translation: [0, 0.50, 0]
  bone :spine, parent: :pelvis, translation: [0, 0.25, 0]
  bone :head, parent: :spine, translation: [0, 0.56, 0]
  mirror :left, :right do
    bone :shoulder, parent: :spine, translation: [-0.57, 0.16, 0]
    bone :elbow, parent: :shoulder, translation: [-0.01, -0.23, 0]
    bone :hand, parent: :elbow, translation: [-0.14, -0.17, 0.04]
    bone :hip, parent: :pelvis, translation: [-0.26, 0, 0]
    bone :knee, parent: :hip, translation: [0, -0.16, 0]
    bone :foot, parent: :knee, translation: [0, -0.13, 0]
  end
  socket :helmet, bone: :head, translation: [0, 0.31, 0]
  socket :chestplate, bone: :spine
  socket :cloak, bone: :spine, translation: [0, 0.20, -0.25]
  socket :weapon, bone: :right_hand, translation: [0.08, 0.19, -0.04]
  socket :shield, bone: :left_hand, translation: [-0.04, 0.18, 0.18]
  socket :ornaments, bone: :pelvis
end

skeleton :quadruped do
  bone :root
  bone :body, parent: :root, translation: [0, 0.5, 0]
  bone :neck, parent: :body, translation: [0, 0.06, 0.33]
  bone :head, parent: :neck, translation: [0, 0.08, 0.19]
  bone :jaw, parent: :head, translation: [0, -0.17, 0.15]
  bone :tail, parent: :body, translation: [0, -0.02, -0.65]
  mirror :left, :right do
    bone :front_leg, parent: :body, translation: [-0.29, -0.08, 0.43]
    bone :front_paw, parent: :front_leg, translation: [0, -0.26, 0]
    bone :rear_leg, parent: :body, translation: [-0.29, -0.08, -0.43]
    bone :rear_paw, parent: :rear_leg, translation: [0, -0.26, 0]
  end
end

# Eight leg roots and knees shared by spider and scorpion kits.
def arachnid_joints
  joints = [
    [:body, :root, [0, 0.43, 0.1], "cephalothorax"],
    [:abdomen, :body, [0, 0.46, -0.03], "abdomen"],
    [:left_fang, :body, [-0.12, 0.37, 0.52], "fang_0"],
    [:right_fang, :body, [0.12, 0.37, 0.52], "fang_1"],
    [:eyes, :body, [0, 0.52, 0.5], /\Aeye_\d\z/]
  ]
  [-1, 1].each_with_index do |side, i|
    4.times do |leg|
      z = -0.48 + leg * 0.28
      reach = leg.between?(1, 2) ? 0.73 : 0.63
      hip = :"leg_#{i}_#{leg}"
      joints << [hip, :body, [side * 0.28, 0.44, z], "#{hip}_upper"]
      joints << [:"#{hip}_knee", hip, [side * reach, 0.39, z], /\A#{hip}_(joint|lower)\z/]
    end
  end
  joints
end

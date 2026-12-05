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

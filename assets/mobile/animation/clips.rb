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

# frozen_string_literal: true
# Prototype models in local coordinates, facing +Z. Parts are independently named.
model :chibi do
  part :torso, shape: :oval, mesh: :torso, at: [0,0.75,0], size: [0.53,0.61,0.38], material: :cloth, tint: [0.40,0.63,0.95]
  part :head, shape: :oval, mesh: :head, at: [0,1.55,0], size: [0.63,0.61,0.54], material: :cloth, tint: [1,0.86,0.72]
  part :helmet, shape: :oval, mesh: :helmet, at: [0,1.90,0], size: [0.66,0.35,0.57], material: :metal, tint: [0.40,0.63,0.95]
  %i[left right].zip([-1,1]).each do |side, sign|
    part :"#{side}_boot", shape: :oval, mesh: :boot, at: [sign*0.26,0.23,0], size: [0.23,0.25,0.31], material: :cloth, tint: [0.43,0.32,0.25]
    part :"#{side}_shoulder", shape: :oval, mesh: :shoulder, at: [sign*0.58,0.91,0], size: [0.25,0.24,0.26], material: :metal, tint: [0.40,0.63,0.95]
    part :"#{side}_arm", shape: :oval, mesh: :arm, at: [sign*0.58,0.62,0], size: [0.18,0.34,0.18], material: :cloth, tint: [1,0.86,0.72]
    part :"#{side}_eye", shape: :oval, mesh: :eye, at: [sign*0.22,1.58,0.50], size: [0.078,0.10,0.045], material: :cloth, tint: [0.11,0.12,0.10]
  end
  part :scarf, shape: :oval, mesh: :scarf, at: [0,1.02,0], size: [0.48,0.13,0.41], material: :cloth, tint: [0.8,0.24,0.18]
  part :shield, shape: :oval, mesh: :shield, at: [-0.76,0.69,0.22], size: [0.36,0.49,0.12], material: :metal, tint: [0.4,0.63,0.95]
  part :sword, shape: :box, mesh: :sword, at: [0.80,1.03,0], size: [0.14,0.71,0.13], material: :metal, tint: [0.95,0.97,1]
  part :sword_guard, shape: :box, mesh: :sword_guard, at: [0.80,0.70,0], size: [0.22,0.08,0.12], material: :metal, tint: [0.92,0.66,0.29]
end

# Alternative equipment parts share the same local attachment coordinates.
model :gear_variants do
  part :cloth_helm, shape: :oval, mesh: :wizard_hat, at: [0,2.05,0], size: [0.80,0.66,0.72], material: :cloth, tint: [0.49,0.35,0.82]
  part :leather_helm, shape: :oval, mesh: :leather_cap, at: [0,1.91,0], size: [0.67,0.32,0.58], material: :cloth, tint: [0.64,0.40,0.24]
  part :plate_chest, shape: :oval, mesh: :plate_chest, at: [0,0.75,0], size: [0.56,0.60,0.40], material: :metal, tint: [0.72,0.78,0.89]
  part :leather_chest, shape: :oval, mesh: :leather_chest, at: [0,0.75,0], size: [0.55,0.60,0.40], material: :cloth, tint: [0.68,0.43,0.26]
  part :axe, shape: :oval, mesh: :axe_head, at: [0.80,1.35,0], size: [0.36,0.34,0.19], material: :metal, tint: [0.88,0.90,0.94]
  part :staff, shape: :oval, mesh: :staff, at: [0.80,1.02,0], size: [0.24,0.97,0.24], material: :cloth, tint: [0.75,0.52,0.25]
  part :bow, shape: :oval, mesh: :bow, at: [0.80,0.95,0], size: [0.32,0.75,0.19], material: :cloth, tint: [0.83,0.58,0.28]
  part :focus, shape: :oval, mesh: :focus, at: [-0.76,0.8,0.16], size: [0.24,0.24,0.24], material: :metal, tint: [0.57,0.83,1.0]
  part :cape, shape: :oval, mesh: :cape, at: [0,0.72,-0.39], size: [0.60,0.63,0.18], material: :cloth, tint: [0.48,0.22,0.65]
end

model :oak do
  part :trunk, shape: :box, at: [0,0,0], size: [0.46,2.3,0.46], material: :cloth, tint: [0.5,0.32,0.19]
  part :crown, shape: :oval, at: [0,2.65,0], size: [1.25,1.4,1.15], material: :ground, tint: [0.65,0.90,0.48]
  part :branch, shape: :oval, at: [0.55,2.35,0.3], size: [0.77,0.82,0.75], material: :ground, tint: [0.75,0.95,0.58]
end

model :rock do
  part :stone, shape: :oval, at: [0,0.22,0], size: [0.65,0.38,0.47], material: :metal, tint: [0.62,0.65,0.60]
end

scene :woodland_clearing do
  part :terrain, shape: :plane, at: [0,0,0], size: [14,1,14], material: :ground, repeat: 7
  [-1,1].each do |side|
    tint = side == -1 ? [0.4,0.64,0.95] : [0.95,0.43,0.29]
    [2.4,4.5].each_with_index do |distance, rank|
      3.times do |column|
        part :"slot_#{side == -1 ? 'hero' : 'enemy'}_#{rank}_#{column}", shape: :box,
          at: [(column-1)*2.1,0.015,distance*side], size: [1.65,0.05,1.65], material: :metal, tint: tint
      end
    end
  end
  [-5.5,5.5].each_with_index do |x, side|
    [-4,0,4].each_with_index do |z, row|
      instance :"tree_#{side}_#{row}", of: :oak, at: [x,0,z]
      instance :"rock_#{side}_#{row}", of: :rock, at: [x-0.65,0,z+0.65]
    end
  end
end

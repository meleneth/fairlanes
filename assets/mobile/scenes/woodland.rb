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

# Every monster is a collection of independently replaceable named parts.
model :scarecrow do
  part :post, shape: :box, at: [0,0,0], size: [0.18,1.8,0.18], material: :cloth, tint: [0.45,0.30,0.16]
  part :crossbar, shape: :box, at: [0,1.15,0], size: [1.6,0.14,0.16], material: :cloth, tint: [0.58,0.38,0.18]
  part :shirt, shape: :oval, mesh: :torso, at: [0,1.05,0], size: [0.47,0.48,0.22], material: :cloth, tint: [0.9,0.60,0.24]
  part :head, shape: :oval, mesh: :head, at: [0,1.65,0], size: [0.34,0.36,0.32], material: :cloth, tint: [1,0.85,0.49]
  part :hat, shape: :oval, mesh: :wizard_hat, at: [0,1.94,0], size: [0.46,0.25,0.42], material: :cloth, tint: [0.83,0.66,0.27]
  part :target, shape: :oval, mesh: :eye, at: [0,1.1,0.23], size: [0.26,0.26,0.05], material: :cloth, tint: [0.8,0.18,0.12]
  part :bullseye, shape: :oval, mesh: :eye, at: [0,1.1,0.28], size: [0.11,0.11,0.03], material: :cloth, tint: [1,0.92,0.67]
end

# Shared animal kit. Dimensions are local radii; ears, paws and tails are
# individually addressable even when they reuse the same source mesh.
{
  mouse: [[0.36,0.27,0.53], [0.30,0.28,0.28], [0.16,0.17,0.08], [0.57,0.55,0.53]],
  hare: [[0.43,0.40,0.53], [0.32,0.35,0.32], [0.12,0.40,0.09], [0.83,0.68,0.47]],
  cat: [[0.36,0.36,0.65], [0.33,0.34,0.30], [0.16,0.20,0.10], [0.87,0.60,0.29]],
  badger: [[0.58,0.39,0.68], [0.38,0.33,0.35], [0.12,0.10,0.08], [0.42,0.44,0.46]],
  wolf: [[0.47,0.45,0.69], [0.36,0.36,0.39], [0.14,0.25,0.10], [0.51,0.63,0.45]]
}.each do |name, (body, head, ear, fur)|
  model name do
    part :body, shape: :oval, mesh: :torso, at: [0,body[1]+0.15,0], size: body, material: :cloth, tint: fur
    part :head, shape: :oval, mesh: :head, at: [0,body[1]+0.30,body[2]*0.75], size: head, material: :cloth, tint: fur
    [-1,1].each_with_index do |sign, index|
      part :"ear_#{index}", shape: :oval, mesh: :arm, at: [sign*head[0]*0.65,body[1]+0.30+head[1]*0.8,body[2]*0.72], size: ear, material: :cloth, tint: fur
      part :"eye_#{index}", shape: :oval, mesh: :eye, at: [sign*head[0]*0.55,body[1]+0.37,body[2]*0.75+head[2]*0.84], size: [0.055,0.066,0.035], material: :cloth, tint: [0.08,0.06,0.05]
      [-1,1].each_with_index do |rank, row|
        part :"paw_#{index}_#{row}", shape: :oval, mesh: :boot, at: [sign*body[0]*0.65,0.17,rank*body[2]*0.58], size: [0.13,0.18,0.19], material: :cloth, tint: fur
      end
    end
    part :muzzle, shape: :oval, mesh: :head, at: [0,body[1]+0.19,body[2]*0.75+head[2]*0.8], size: [head[0]*0.64,0.13,0.20], material: :cloth, tint: [0.89,0.83,0.72]
    part :nose, shape: :oval, mesh: :eye, at: [0,body[1]+0.24,body[2]*0.75+head[2]+0.14], size: [0.085,0.06,0.05], material: :cloth, tint: [0.13,0.09,0.07]
    part :tail, shape: :oval, mesh: :arm, at: [0,body[1]+0.10,-body[2]-0.15], size: [0.09,name == :hare ? 0.13 : 0.16,name == :hare ? 0.13 : 0.37], material: :cloth, tint: fur
  end
end

model :slime do
  part :body, shape: :oval, mesh: :head, at: [0,0.45,0], size: [0.72,0.52,0.63], material: :ground, tint: [0.52,1,0.34]
  part :crown, shape: :oval, mesh: :head, at: [0,0.77,-0.06], size: [0.46,0.24,0.42], material: :ground, tint: [0.76,1,0.48]
  [-1,1].each_with_index do |sign,i|
    part :"eye_#{i}", shape: :oval, mesh: :eye, at: [sign*0.21,0.58,0.52], size: [0.10,0.13,0.07], material: :cloth, tint: [0.09,0.14,0.08]
  end
end

model :toad do
  part :body, shape: :oval, mesh: :torso, at: [0,0.42,0], size: [0.58,0.38,0.56], material: :ground, tint: [0.47,0.94,0.35]
  part :head, shape: :oval, mesh: :head, at: [0,0.55,0.36], size: [0.53,0.27,0.36], material: :ground, tint: [0.75,1,0.38]
  [-1,1].each_with_index do |sign,i|
    part :"haunch_#{i}", shape: :oval, mesh: :boot, at: [sign*0.52,0.22,-0.2], size: [0.26,0.27,0.36], material: :ground, tint: [0.43,0.75,0.28]
    part :"eye_stalk_#{i}", shape: :oval, mesh: :head, at: [sign*0.33,0.83,0.38], size: [0.19,0.22,0.19], material: :ground, tint: [0.75,1,0.45]
    part :"eye_#{i}", shape: :oval, mesh: :eye, at: [sign*0.33,0.86,0.53], size: [0.11,0.11,0.06], material: :cloth, tint: [0.95,0.56,0.10]
  end
end

model :barkling do
  part :trunk, shape: :oval, mesh: :torso, at: [0,0.79,0], size: [0.48,0.69,0.42], material: :cloth, tint: [0.53,0.30,0.13]
  part :head, shape: :oval, mesh: :head, at: [0,1.43,0], size: [0.46,0.39,0.38], material: :cloth, tint: [0.60,0.39,0.17]
  part :foliage, shape: :oval, mesh: :head, at: [0,1.80,0], size: [0.65,0.40,0.58], material: :ground, tint: [0.67,1,0.38]
  [-1,1].each_with_index do |sign,i|
    part :"branch_#{i}", shape: :oval, mesh: :arm, at: [sign*0.57,0.9,0], size: [0.19,0.43,0.20], material: :cloth, tint: [0.62,0.38,0.16]
    part :"root_#{i}", shape: :oval, mesh: :boot, at: [sign*0.25,0.16,0.16], size: [0.23,0.17,0.32], material: :cloth, tint: [0.48,0.27,0.12]
    part :"eye_#{i}", shape: :oval, mesh: :eye, at: [sign*0.17,1.46,0.35], size: [0.08,0.10,0.04], material: :cloth, tint: [1,0.83,0.23]
  end
end

monster_model :field_mouse, of: :mouse
monster_model :bumpkin_hare, of: :hare
monster_model :scaredy_cat, of: :cat
monster_model :honey_badger, of: :badger
monster_model :grass_wolf, of: :wolf
monster_model :mire_squish, of: :slime
monster_model :poison_toad, of: :toad
monster_model :bark_smack, of: :barkling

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

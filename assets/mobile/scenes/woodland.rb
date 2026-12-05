# frozen_string_literal: true
# Prototype models in local coordinates, facing +Z. Parts are independently named.
rigs = File.expand_path("../animation/rigs.rb", __dir__)
instance_eval(File.read(rigs), rigs)

model :chibi do
  skeleton :humanoid
  part :torso, attach_to: :chestplate, shape: :oval, mesh: :torso, texture: "characters/parts/torso", at: [0,0.75,0], size: [0.53,0.61,0.38], material: :cloth, tint: [0.40,0.63,0.95]
  part :head, attach_to: :head, shape: :oval, mesh: :head, texture: "characters/parts/head", at: [0,1.55,0], size: [0.63,0.61,0.54], material: :cloth, tint: [1,0.86,0.72]
  part :helmet, attach_to: :helmet, shape: :oval, mesh: :helmet, texture: "characters/parts/helmet", at: [0,1.90,0], size: [0.66,0.35,0.57], material: :metal, tint: [0.40,0.63,0.95]
  %i[left right].zip([-1,1]).each do |side, sign|
    part :"#{side}_boot", attach_to: :"#{side}_foot", shape: :oval, mesh: :boot, texture: "characters/parts/boot", at: [sign*0.26,0.23,0], size: [0.23,0.25,0.31], material: :cloth, tint: [0.43,0.32,0.25]
    part :"#{side}_shoulder", attach_to: :"#{side}_shoulder", shape: :oval, mesh: :shoulder, texture: "characters/parts/shoulder", at: [sign*0.58,0.91,0], size: [0.25,0.24,0.26], material: :metal, tint: [0.40,0.63,0.95]
    part :"#{side}_arm", attach_to: :"#{side}_elbow", shape: :oval, mesh: :arm, texture: "characters/parts/arm", at: [sign*0.58,0.62,0], size: [0.18,0.34,0.18], material: :cloth, tint: [1,0.86,0.72]
    part :"#{side}_eye", attach_to: :head, shape: :oval, mesh: :eye, texture: "characters/parts/eye", at: [sign*0.22,1.58,0.50], size: [0.078,0.10,0.045], material: :cloth, tint: [0.11,0.12,0.10]
  end
  part :shield, attach_to: :shield, shape: :oval, mesh: :shield, texture: "characters/parts/shield", at: [-0.76,0.69,0.22], size: [0.36,0.49,0.12], material: :metal, tint: [0.4,0.63,0.95]
  part :sword, attach_to: :weapon, shape: :box, mesh: :sword, texture: "characters/parts/sword", at: [0.80,1.03,0], size: [0.14,0.71,0.13], material: :metal, tint: [0.95,0.97,1]
  part :sword_guard, attach_to: :weapon, shape: :box, mesh: :sword_guard, texture: "characters/parts/sword_guard", at: [0.80,0.70,0], size: [0.22,0.08,0.12], material: :metal, tint: [0.92,0.66,0.29]
end

# Alternative equipment parts share the same local attachment coordinates.
model :gear_variants do
  skeleton :humanoid
  part :cloth_helm, attach_to: :helmet, shape: :oval, mesh: :wizard_hat, texture: "characters/parts/wizard_hat", at: [0,2.45,0], size: [0.88,0.35,0.79], material: :cloth, tint: [0.49,0.35,0.82]
  part :leather_helm, attach_to: :helmet, shape: :oval, mesh: :leather_cap, texture: "characters/parts/leather_cap", at: [0,1.91,0], size: [0.67,0.32,0.58], material: :cloth, tint: [0.64,0.40,0.24]
  part :plate_chest, attach_to: :chestplate, shape: :oval, mesh: :plate_chest, texture: "characters/parts/plate_chest", at: [0,0.75,0], size: [0.56,0.60,0.40], material: :metal, tint: [0.72,0.78,0.89]
  part :leather_chest, attach_to: :chestplate, shape: :oval, mesh: :leather_chest, texture: "characters/parts/leather_chest", at: [0,0.75,0], size: [0.55,0.60,0.40], material: :cloth, tint: [0.68,0.43,0.26]
  part :axe, attach_to: :weapon, shape: :oval, mesh: :axe_head, texture: "characters/parts/axe_head", at: [0.80,1.35,0], size: [0.36,0.34,0.19], material: :metal, tint: [0.88,0.90,0.94]
  part :staff, attach_to: :weapon, shape: :oval, mesh: :staff, texture: "characters/parts/staff", at: [0.80,1.02,0], size: [0.24,0.97,0.24], material: :cloth, tint: [0.75,0.52,0.25]
  part :bow, attach_to: :weapon, shape: :oval, mesh: :bow, texture: "characters/parts/bow", at: [0.80,0.95,0], size: [0.32,0.75,0.19], material: :cloth, tint: [0.83,0.58,0.28]
  part :focus, attach_to: :shield, shape: :oval, mesh: :focus, texture: "characters/parts/focus", at: [-0.76,0.8,0.16], size: [0.24,0.24,0.24], material: :metal, tint: [0.57,0.83,1.0]
  part :cape, attach_to: :cloak, shape: :oval, mesh: :cape, texture: "characters/parts/cape", at: [0,0.96,-0.46], size: [0.54,0.39,0.18], material: :cloth, tint: [0.48,0.22,0.65]
end


# Small modular silhouette accents; all attachment positions use hero local space.
model :hero_details do
  skeleton :humanoid
  part :hair_short, attach_to: :head, shape: :oval, mesh: :head, at: [0,1.90,-0.14], size: [0.55,0.27,0.47], material: :cloth, tint: [0.23,0.12,0.07]
  part :hair_long, attach_to: :head, shape: :oval, mesh: :head, at: [0,1.56,-0.40], size: [0.49,0.55,0.25], material: :cloth, tint: [0.75,0.47,0.16]
  part :hair_crest, attach_to: :head, shape: :oval, mesh: :horn, at: [0,1.99,-0.08], size: [0.20,0.36,0.35], material: :cloth, tint: [0.28,0.18,0.12]
  part :beard, attach_to: :head, shape: :oval, mesh: :head, at: [0,1.28,0.43], size: [0.28,0.23,0.15], material: :cloth, tint: [0.29,0.17,0.10]
  part :robe_skirt, attach_to: :ornaments, shape: :oval, mesh: :cape, at: [0,0.43,0], size: [0.55,0.48,0.38], material: :cloth, tint: [0.36,0.25,0.68]
  part :robe_sash, attach_to: :ornaments, shape: :oval, at: [0,0.67,0], size: [0.55,0.09,0.40], material: :cloth, tint: [0.90,0.72,0.33]
  part :leather_belt, attach_to: :ornaments, shape: :oval, at: [0,0.55,0], size: [0.55,0.10,0.41], material: :cloth, tint: [0.30,0.17,0.09]
  part :leather_buckle, attach_to: :ornaments, shape: :box, at: [0,0.55,0.42], size: [0.18,0.16,0.08], material: :metal, tint: [0.78,0.58,0.26]
  part :plate_crest, attach_to: :chestplate, shape: :oval, mesh: :focus, at: [0,0.93,0.40], size: [0.18,0.23,0.10], material: :metal, tint: [0.95,0.73,0.29]
  part :staff_gem, attach_to: :weapon, shape: :oval, mesh: :focus, at: [0.80,1.92,0], size: [0.17,0.23,0.17], material: :metal, tint: [0.48,0.94,1]
  part :blade_gem, attach_to: :weapon, shape: :oval, mesh: :focus, at: [0.80,0.76,0.11], size: [0.09,0.11,0.06], material: :metal, tint: [0.61,0.83,1]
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
  part :post, shape: :box, mesh: :scarecrow_beam, texture: "monsters/scarecrow/post", at: [0,0,0], size: [0.18,1.8,0.18], material: :cloth, tint: [0.45,0.30,0.16]
  part :crossbar, shape: :box, mesh: :scarecrow_beam, texture: "monsters/scarecrow/crossbar", at: [0,1.15,0], size: [1.6,0.14,0.16], material: :cloth, tint: [0.58,0.38,0.18]
  part :shirt, shape: :oval, mesh: :torso, texture: "monsters/scarecrow/shirt", at: [0,1.05,0], size: [0.47,0.48,0.22], material: :cloth, tint: [0.9,0.60,0.24]
  part :head, shape: :oval, mesh: :head, texture: "monsters/scarecrow/head", at: [0,1.65,0], size: [0.34,0.36,0.32], material: :cloth, tint: [1,0.85,0.49]
  part :hat, shape: :oval, mesh: :wizard_hat, texture: "monsters/scarecrow/hat", at: [0,1.94,0], size: [0.46,0.25,0.42], material: :cloth, tint: [0.83,0.66,0.27]
  part :target, shape: :oval, mesh: :eye, texture: "monsters/scarecrow/target", at: [0,1.1,0.23], size: [0.26,0.26,0.05], material: :cloth, tint: [0.8,0.18,0.12]
  part :bullseye, shape: :oval, mesh: :eye, texture: "monsters/scarecrow/bullseye", at: [0,1.1,0.28], size: [0.11,0.11,0.03], material: :cloth, tint: [1,0.92,0.67]
end

# Shared animal kit. Dimensions are local radii; ears, paws and tails are
# individually addressable even when they reuse the same source mesh.
{
  mouse: [[0.36,0.27,0.53], [0.30,0.28,0.28], [0.16,0.17,0.08], [0.57,0.55,0.53]],
  hare: [[0.43,0.40,0.53], [0.32,0.35,0.32], [0.12,0.40,0.09], [0.83,0.68,0.47]],
  dust_hare: [[0.39,0.38,0.55], [0.30,0.32,0.31], [0.105,0.46,0.085], [0.85,0.72,0.46]],
  cat: [[0.36,0.36,0.65], [0.33,0.34,0.30], [0.16,0.20,0.10], [0.87,0.60,0.29]],
  badger: [[0.58,0.39,0.68], [0.38,0.33,0.35], [0.12,0.10,0.08], [0.42,0.44,0.46]],
  squirrel: [[0.32,0.43,0.39], [0.31,0.30,0.29], [0.10,0.19,0.09], [0.82,0.43,0.20]],
  wolf: [[0.47,0.31,0.72], [0.36,0.32,0.39], [0.14,0.23,0.09], [0.51,0.63,0.45]]
}.each do |name, (body, head, ear, fur)|
  model name do
    wolf_rig = name == :wolf
    if wolf_rig
      skeleton :quadruped, proportions: {
        body: { translation: [0, body[1] + 0.15, 0] },
        head: { translation: [0, 0.09, body[2] * 0.75 - 0.33] },
        tail: { translation: [0, -0.05, -body[2] * 0.88] }
      }
    end
    part :body, attach_to: (wolf_rig ? :body : nil), shape: :oval, mesh: :torso, texture: "monsters/#{name}/body", at: [0,body[1]+0.15,0], size: body, material: :cloth, tint: fur
    part :head, attach_to: (wolf_rig ? :head : nil), shape: :oval, mesh: :head, texture: "monsters/#{name}/head", at: [0,body[1]+0.30,body[2]*0.75], size: head, material: :cloth, tint: fur
    [-1,1].each_with_index do |sign, index|
      part :"ear_#{index}", attach_to: (wolf_rig ? :head : nil), shape: :oval, mesh: (name == :wolf || name == :cat ? :wolf_ear : (name == :mouse ? :head : :arm)), texture: "monsters/#{name}/ear", at: [sign*head[0]*0.65,body[1]+0.30+head[1]*0.9,body[2]*0.72], size: ear, material: :cloth, tint: fur
      part :"eye_#{index}", attach_to: (wolf_rig ? :head : nil), shape: :oval, mesh: :eye, texture: "monsters/#{name}/eye", at: [sign*head[0]*0.55,body[1]+0.37,body[2]*0.75+head[2]*0.84], size: [0.055,0.066,0.035], material: :cloth, tint: [0.08,0.06,0.05]
      [-1,1].each_with_index do |rank, row|
        part :"paw_#{index}_#{row}", attach_to: (wolf_rig ? :"#{sign < 0 ? :left : :right}_#{rank < 0 ? :rear : :front}_paw" : nil), shape: :oval, mesh: :boot, texture: "monsters/#{name}/paw", at: [sign*body[0]*0.65,0.17,rank*body[2]*0.58], size: [0.13,0.18,0.19], material: :cloth, tint: fur
      end
    end
    part :muzzle, attach_to: (wolf_rig ? :jaw : nil), shape: :oval, mesh: (name == :wolf ? :wolf_muzzle : :head), texture: "monsters/#{name}/muzzle", at: [0,body[1]+0.19,body[2]*0.75+head[2]*(name == :wolf ? 0.84 : 0.8)], size: (name == :wolf ? [head[0]*0.50,0.13,0.28] : [head[0]*0.64,0.13,0.20]), material: :cloth, tint: [0.89,0.83,0.72]
    part :nose, attach_to: (wolf_rig ? :head : nil), shape: :oval, mesh: :eye, texture: "monsters/#{name}/nose", at: [0,body[1]+0.24,body[2]*0.75+head[2]+(name == :wolf ? 0.20 : 0.14)], size: [0.085,0.06,0.05], material: :cloth, tint: [0.13,0.09,0.07]
    case name
    when :mouse
      # A long, narrow segmented tail and prominent round ears distinguish the mouse.
      4.times do |i|
        part :"tail_#{i}", shape: :oval, mesh: :arm, texture: "monsters/mouse/tail", at: [0.035*i,0.25+0.025*i,-body[2]-0.12-i*0.15], size: [0.052-i*0.008,0.052-i*0.008,0.11], material: :cloth, tint: [0.76,0.49,0.46]
      end
    when :hare, :dust_hare
      part :tail, shape: :oval, mesh: :head, texture: "monsters/#{name}/tail", at: [0,body[1]+0.10,-body[2]], size: [0.16,0.16,0.15], material: :cloth, tint: [0.96,0.88,0.76]
      [-1,1].each_with_index do |sign,i|
        part :"haunch_#{i}", shape: :oval, mesh: :boot, texture: "monsters/#{name}/haunch", at: [sign*0.30,0.32,-0.25], size: [0.22,0.27,0.34], material: :cloth, tint: fur
        part :"inner_ear_#{i}", shape: :oval, mesh: :arm, texture: "monsters/#{name}/inner_ear", at: [sign*head[0]*0.65,body[1]+0.30+head[1]*0.9,body[2]*0.72+0.065], size: [0.065,0.29,0.035], material: :cloth, tint: [0.86,0.49,0.47]
      end
    when :cat
      4.times do |i|
        part :"tail_#{i}", shape: :oval, mesh: :arm, texture: "monsters/cat/tail", at: [0,body[1]+0.12+i*0.17,-body[2]-0.10-i*0.055], size: [0.075,0.13,0.085], material: :cloth, tint: fur
      end
    when :squirrel
      # Large swept-up plume, assembled from overlapping independently named lobes.
      [[0,0.48,-0.43],[0,0.76,-0.62],[0,1.08,-0.68],[0,1.37,-0.60]].zip(
        [[0.17,0.22,0.22],[0.27,0.32,0.28],[0.32,0.37,0.27],[0.24,0.30,0.23]]
      ).each_with_index do |(pos, size), i|
        part :"tail_#{i}", shape: :oval, mesh: :torso, texture: "monsters/squirrel/tail", at: pos, size: size, material: :cloth, tint: [0.92,0.48,0.23]
      end
    when :badger
      part :tail, shape: :oval, mesh: :arm, texture: "monsters/badger/tail", at: [0,body[1],-body[2]-0.08], size: [0.13,0.12,0.18], material: :cloth, tint: fur
      part :mantle, shape: :oval, mesh: :torso, texture: "monsters/badger/mantle", at: [0,body[1]+0.35,-0.05], size: [0.48,0.20,0.59], material: :cloth, tint: [0.76,0.75,0.68]
      part :crown, shape: :oval, mesh: :head, texture: "monsters/badger/crown", at: [0,body[1]+0.52,body[2]*0.75], size: [0.30,0.16,0.30], material: :cloth, tint: [0.76,0.75,0.68]
    else
      part :tail, attach_to: (wolf_rig ? :tail : nil), shape: :oval, mesh: :arm, texture: "monsters/#{name}/tail", at: [0,body[1]+0.10,-body[2]-(name == :wolf ? 0.02 : 0.15)], size: [name == :wolf ? 0.15 : 0.09,name == :hare ? 0.13 : 0.16,name == :hare ? 0.13 : 0.37], material: :cloth, tint: fur
    end
  end
end

model :slime do
  part :body, shape: :oval, mesh: :head, texture: "monsters/slime/body", at: [0,0.45,0], size: [0.72,0.52,0.63], material: :ground, tint: [0.52,1,0.34]
  part :crown, shape: :oval, mesh: :head, texture: "monsters/slime/crown", at: [0,0.77,-0.06], size: [0.46,0.24,0.42], material: :ground, tint: [0.76,1,0.48]
  [-1,1].each_with_index do |sign,i|
    part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/slime/eye", at: [sign*0.21,0.58,0.52], size: [0.10,0.13,0.07], material: :cloth, tint: [0.09,0.14,0.08]
  end
end

model :toad do
  part :body, shape: :oval, mesh: :torso, texture: "monsters/toad/body", at: [0,0.42,0], size: [0.58,0.38,0.56], material: :ground, tint: [0.47,0.94,0.35]
  part :head, shape: :oval, mesh: :head, texture: "monsters/toad/head", at: [0,0.55,0.36], size: [0.53,0.27,0.36], material: :ground, tint: [0.75,1,0.38]
  [-1,1].each_with_index do |sign,i|
    part :"haunch_#{i}", shape: :oval, mesh: :boot, texture: "monsters/toad/haunch", at: [sign*0.52,0.22,-0.2], size: [0.26,0.27,0.36], material: :ground, tint: [0.43,0.75,0.28]
    part :"eye_stalk_#{i}", shape: :oval, mesh: :head, texture: "monsters/toad/eye_stalk", at: [sign*0.33,0.83,0.38], size: [0.19,0.22,0.19], material: :ground, tint: [0.75,1,0.45]
    part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/toad/eye", at: [sign*0.33,0.86,0.53], size: [0.11,0.11,0.06], material: :cloth, tint: [0.95,0.56,0.10]
  end
end

model :barkling do
  part :trunk, shape: :oval, mesh: :torso, texture: "monsters/barkling/trunk", at: [0,0.79,0], size: [0.48,0.69,0.42], material: :cloth, tint: [0.53,0.30,0.13]
  part :head, shape: :oval, mesh: :head, texture: "monsters/barkling/head", at: [0,1.43,0], size: [0.46,0.39,0.38], material: :cloth, tint: [0.60,0.39,0.17]
  part :foliage, shape: :oval, mesh: :head, texture: "monsters/barkling/foliage", at: [0,1.80,0], size: [0.65,0.40,0.58], material: :ground, tint: [0.67,1,0.38]
  [-1,1].each_with_index do |sign,i|
    part :"branch_#{i}", shape: :oval, mesh: :arm, texture: "monsters/barkling/branch", at: [sign*0.57,0.9,0], size: [0.19,0.43,0.20], material: :cloth, tint: [0.62,0.38,0.16]
    part :"root_#{i}", shape: :oval, mesh: :boot, texture: "monsters/barkling/root", at: [sign*0.25,0.16,0.16], size: [0.23,0.17,0.32], material: :cloth, tint: [0.48,0.27,0.12]
    part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/barkling/eye", at: [sign*0.17,1.46,0.35], size: [0.08,0.10,0.04], material: :cloth, tint: [1,0.83,0.23]
  end
end

model :briar_hexling do
  part :trunk, shape: :oval, mesh: :torso, texture: "monsters/briar_hexling/trunk", at: [0,0.79,0], size: [0.48,0.69,0.42], material: :cloth, tint: [0.45,0.24,0.38]
  part :head, shape: :oval, mesh: :head, texture: "monsters/briar_hexling/head", at: [0,1.43,0], size: [0.46,0.39,0.38], material: :cloth, tint: [0.49,0.30,0.40]
  part :foliage, shape: :oval, mesh: :head, texture: "monsters/briar_hexling/foliage", at: [0,1.80,0], size: [0.65,0.40,0.58], material: :ground, tint: [0.51,0.33,0.62]
  [-1,1].each_with_index do |sign,i|
    part :"branch_#{i}", shape: :oval, mesh: :arm, texture: "monsters/briar_hexling/branch", at: [sign*0.57,0.9,0], size: [0.19,0.43,0.20], material: :cloth, tint: [0.46,0.25,0.37]
    part :"root_#{i}", shape: :oval, mesh: :boot, texture: "monsters/briar_hexling/root", at: [sign*0.25,0.16,0.16], size: [0.23,0.17,0.32], material: :cloth, tint: [0.37,0.23,0.31]
    part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/briar_hexling/eye", at: [sign*0.17,1.46,0.35], size: [0.08,0.10,0.04], material: :cloth, tint: [0.95,0.56,0.22]
  end
end

monster_model :briar_hexling, of: :briar_hexling

monster_model :field_mouse, of: :mouse
monster_model :bumpkin_hare, of: :hare
monster_model :dust_hare, of: :dust_hare
monster_model :squirrel_brigand, of: :squirrel
monster_model :scaredy_cat, of: :cat
monster_model :honey_badger, of: :badger
monster_model :grass_wolf, of: :wolf
monster_model :mire_squish, of: :slime
monster_model :poison_toad, of: :toad
monster_model :bark_smack, of: :barkling

# Arthropods: shared abdomen, joints, legs and eyes; scorpions add claws and tail.
{
  spider: [[0.39,0.29,0.46], [0.30,0.22,0.28], [0.30,0.22,0.18], false],
  scorpion: [[0.35,0.26,0.50], [0.30,0.22,0.28], [0.78,0.57,0.29], true],
  blind_scorpion: [[0.35,0.26,0.50], [0.30,0.22,0.28], [0.72,0.68,0.60], true],
  tarantula: [[0.47,0.36,0.53], [0.37,0.28,0.32], [0.52,0.34,0.21], false],
  glass_scorpion: [[0.35,0.26,0.50], [0.30,0.22,0.28], [0.47,0.88,1], true]
}.each do |name, (body, head, color, claws)|
  texture_set = { scorpion: "sand_scorpion" }.fetch(name, name)
  model name do
    part :abdomen, shape: :oval, mesh: :torso, texture: "monsters/#{texture_set}/abdomen", at: [0,0.49,-0.22], size: body, material: :cloth, tint: color
    part :cephalothorax, shape: :oval, mesh: :head, texture: "monsters/#{texture_set}/cephalothorax", at: [0,0.43,0.33], size: head, material: :cloth, tint: color
    [-1,1].each_with_index do |sign,i|
      4.times do |leg|
        z = -0.48 + leg*0.28
        reach = 0.63 + (leg == 1 || leg == 2 ? 0.10 : 0)
        part :"leg_#{i}_#{leg}_upper", shape: :oval, mesh: :arm, texture: "monsters/#{texture_set}/upper", at: [sign*0.45,0.44,z], size: [0.29,0.07,0.10], material: :cloth, tint: color
        part :"leg_#{i}_#{leg}_joint", shape: :oval, mesh: :head, texture: "monsters/#{texture_set}/joint", at: [sign*reach,0.39,z], size: [0.10,0.11,0.10], material: :cloth, tint: color
        part :"leg_#{i}_#{leg}_lower", shape: :oval, mesh: :arm, texture: "monsters/#{texture_set}/lower", at: [sign*(reach+0.05),0.20,z], size: [0.09,0.23,0.09], material: :cloth, tint: color
      end
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{texture_set}/eye", at: [sign*0.15,0.52,0.56], size: [0.075,0.09,0.06], material: :cloth, tint: (name == :blind_scorpion ? [0.72,0.70,0.65] : [1,0.25,0.10])
      if claws
        part :"claw_arm_#{i}", shape: :oval, mesh: :arm, texture: "monsters/#{texture_set}/claw_arm", at: [sign*0.43,0.39,0.56], size: [0.17,0.10,0.27], material: :cloth, tint: color
        part :"pincer_#{i}", shape: :oval, mesh: sign == -1 ? :pincer_left : :pincer_right, texture: "monsters/#{texture_set}/pincer_#{i}", at: [sign*0.52,0.40,0.84], size: [0.23,0.13,0.20], material: :metal, tint: color
      else
        part :"fang_#{i}", shape: :oval, mesh: :horn, texture: "monsters/#{texture_set}/fang", at: [sign*0.12,0.27,0.59], size: [0.07,0.13,0.09], material: :metal, tint: [0.84,0.76,0.60]
      end
    end
    if claws
      [[0,0.57,-0.64],[0,0.80,-0.80],[0,1.05,-0.80],[0,1.26,-0.62]].each_with_index do |pos,i|
        part :"tail_segment_#{i}", shape: :oval, mesh: :torso, texture: "monsters/#{texture_set}/tail", at: pos, size: [0.15,0.20,0.16], material: :metal, tint: color
      end
      part :stinger, shape: :oval, mesh: :stinger, texture: "monsters/#{texture_set}/stinger", at: [0,1.42,-0.47], size: [0.15,0.22,0.15], material: :metal, tint: name == :glass_scorpion ? [0.69,0.95,1] : [0.83,0.27,0.16]
    end
  end
end

# Flying families share detachable mirrored wings.
{
  bat: [[0.31,0.42,0.25], [0.34,0.30,0.29], [0.37,0.28,0.43], [0.65,0.34,0.53]],
  moth: [[0.25,0.42,0.26], [0.25,0.23,0.22], [0.77,0.72,0.51], [0.86,0.78,0.46]],
  drake: [[0.43,0.47,0.63], [0.38,0.34,0.37], [0.91,0.31,0.15], [0.85,0.48,0.20]]
}.each do |name, (body, head, color, wing)|
  texture_set = { drake: "fire_drake" }.fetch(name, name)
  horn_map = { bat: "ear", moth: "antenna" }.fetch(name, "horn")
  model name do
    part :body, shape: :oval, mesh: :torso, texture: "monsters/#{texture_set}/body", at: [0,0.95,0], size: body, material: :cloth, tint: color
    part :head, shape: :oval, mesh: :head, texture: "monsters/#{texture_set}/head", at: [0,1.24,body[2]*0.70], size: head, material: :cloth, tint: color
    [-1,1].each_with_index do |sign,i|
      part :"wing_#{i}", shape: :oval, mesh: sign == -1 ? :wing_left : :wing_right, texture: "monsters/#{texture_set}/wing_#{i}", at: [sign*0.65,1.12,-0.12], size: [0.66,0.50,0.12], material: :cloth, tint: wing
      part :"horn_#{i}", shape: :oval, mesh: :horn, texture: "monsters/#{texture_set}/#{horn_map}", at: [sign*0.20,1.61,body[2]*0.65], size: [0.12,0.24,0.12], material: :metal, tint: [0.84,0.74,0.55]
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{texture_set}/eye", at: [sign*0.17,1.29,body[2]*0.70+head[2]*0.83], size: [0.075,0.09,0.05], material: :cloth, tint: [1,0.70,0.19]
      part :"foot_#{i}", shape: :oval, mesh: :boot, texture: "monsters/#{texture_set}/foot", at: [sign*0.20,0.59,0.12], size: [0.15,0.18,0.21], material: :cloth, tint: color
    end
    if name == :moth
      [-1,1].each_with_index do |sign,i|
        part :"hindwing_#{i}", shape: :oval, mesh: sign == -1 ? :wing_left : :wing_right, texture: "monsters/#{texture_set}/hindwing_#{i}", at: [sign*0.48,0.78,-0.16], size: [0.48,0.33,0.11], material: :cloth, tint: wing
      end
    end
    if name == :bat
      part :muzzle, shape: :oval, mesh: :head, texture: "monsters/#{texture_set}/muzzle", at: [0,1.13,0.40], size: [0.16,0.10,0.13], material: :cloth, tint: [0.49,0.38,0.43]
      [-1,1].each_with_index do |sign,i|
        part :"fang_#{i}", shape: :oval, mesh: :horn, texture: "monsters/#{texture_set}/fang", at: [sign*0.09,1.02,0.46], size: [0.035,0.075,0.035], material: :cloth, tint: [0.92,0.87,0.75]
      end
    end
    if name == :drake
      part :crest, shape: :oval, mesh: :reptile_crest, texture: "monsters/fire_drake/crest", at: [0,1.68,0.29], size: [0.09,0.20,0.21], material: :metal, tint: [0.95,0.59,0.27]
      part :muzzle, shape: :oval, mesh: :head, texture: "monsters/#{texture_set}/muzzle", at: [0,1.13,0.79], size: [0.28,0.16,0.27], material: :cloth, tint: [1,0.54,0.22]
      3.times do |i|
        part :"tail_#{i}", shape: :oval, mesh: :arm, texture: "monsters/#{texture_set}/tail", at: [0,0.87-i*0.08,-0.55-i*0.21], size: [0.18-i*0.04,0.17-i*0.03,0.20], material: :cloth, tint: color
      end
    end
  end
end

{
  snail: [[0.60,0.44,0.53], [0.60,0.42,0.23]],
  lantern_snail: [[0.63,0.53,0.55], [0.93,0.74,0.26]]
}.each do |name, (shell, color)|
  model name do
    part :foot, shape: :oval, mesh: :torso, texture: "monsters/#{name}/foot", at: [0,0.19,0.12], size: [0.40,0.20,0.76], material: :cloth, tint: [0.57,0.78,0.38]
    part :shell, shape: :oval, mesh: :head, texture: "monsters/#{name}/shell", at: [0,0.61,-0.16], size: shell, material: :cloth, tint: color
    part :shell_ridge, shape: :oval, mesh: :shell_ridge, texture: "monsters/#{name}/ridge", at: [0,0.78,-0.22], size: [0.37,0.43,0.40], material: :metal, tint: [0.84,0.67,0.36]
    part :head, shape: :oval, mesh: :head, texture: "monsters/#{name}/head", at: [0,0.36,0.59], size: [0.29,0.28,0.26], material: :cloth, tint: [0.67,0.86,0.43]
    [-1,1].each_with_index do |sign,i|
      part :"stalk_#{i}", shape: :oval, mesh: :arm, texture: "monsters/#{name}/stalk", at: [sign*0.19,0.67,0.65], size: [0.06,0.30,0.06], material: :cloth, tint: [0.67,0.86,0.43]
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{name}/eye", at: [sign*0.19,0.94,0.69], size: [0.09,0.10,0.08], material: :cloth, tint: [0.15,0.12,0.09]
    end
    if name == :lantern_snail
      part :lantern, shape: :oval, mesh: :focus, texture: "monsters/lantern_snail/lantern", at: [0,1.24,-0.16], size: [0.22,0.30,0.22], material: :metal, tint: [1,0.93,0.37]
    end
  end
end

{
  wisp: [:choir_wisp, [0.62,0.84,1]],
  null_wisp: [:null_mote, [0.53,0.24,0.86]],
  ice_wisp: [:ice_mote, [0.77,0.95,1]]
}.each do |name,(texture_set,color)|
  model name do
    part :core, shape: :oval, mesh: :focus, texture: "monsters/#{texture_set}/core", at: [0,1.07,0], size: [0.37,0.48,0.37], material: :metal, tint: color
    part :crown, shape: :oval, mesh: :horn, texture: "monsters/#{texture_set}/crown", at: [0,1.59,0], size: [0.22,0.43,0.20], material: :metal, tint: color
    [-1,1].each_with_index do |sign,i|
      part :"satellite_#{i}", shape: :oval, mesh: :focus, texture: "monsters/#{texture_set}/satellite", at: [sign*0.54,0.92,0], size: [0.15,0.22,0.15], material: :metal, tint: color
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{texture_set}/eye", at: [sign*0.13,1.14,0.33], size: [0.07,0.09,0.04], material: :cloth, tint: [0.12,0.12,0.24]
    end
    part :trail, shape: :oval, mesh: :stinger, texture: "monsters/#{texture_set}/trail", at: [0,0.49,0], size: [0.20,0.33,0.20], material: :metal, tint: color
  end
end

monster_model :webling_spider, of: :spider
monster_model :tarantula_nomad, of: :tarantula
monster_model :blind_scorpion, of: :blind_scorpion
monster_model :sand_scorpion, of: :scorpion
monster_model :glass_scorpion, of: :glass_scorpion
monster_model :cave_bat, of: :bat
monster_model :echo_moth, of: :moth
monster_model :fire_drake, of: :drake
monster_model :bog_snail, of: :snail
monster_model :snail_lantern, of: :lantern_snail
monster_model :choir_wisp, of: :wisp
monster_model :null_mote, of: :null_wisp
monster_model :ice_mote, of: :ice_wisp

# Large quadrupeds share a body kit but have independent tusks, antlers,
# shoulder humps and muzzle attachments.
{
  boar: [:boar, [0.54,0.43,0.70], [0.43,0.35,0.39], [0.57,0.35,0.25], :tusks],
  stag: [:stag, [0.38,0.47,0.66], [0.29,0.35,0.32], [0.68,0.45,0.27], :antlers],
  bison: [:snowdrift_bison, [0.68,0.58,0.77], [0.49,0.44,0.42], [0.58,0.62,0.70], :horns],
  shield_bison: [:shield_bison, [0.68,0.58,0.77], [0.49,0.44,0.42], [0.47,0.48,0.44], :shield]
}.each do |name,(texture_set,body,head,color,feature)|
  model name do
    part :body, shape: :oval, mesh: :torso, texture: "monsters/#{texture_set}/body", at: [0,0.81,0], size: body, material: :cloth, tint: color
    part :head, shape: :oval, mesh: :head, texture: "monsters/#{texture_set}/head", at: [0,1.03,0.60], size: head, material: :cloth, tint: color
    part :muzzle, shape: :oval, mesh: :beast_muzzle, texture: "monsters/#{texture_set}/muzzle", at: [0,0.88,0.91], size: [head[0]*0.74,0.18,0.26], material: :cloth, tint: [0.69,0.52,0.39]
    part :nose, shape: :oval, mesh: :eye, texture: "monsters/#{texture_set}/nose", at: [0,0.92,1.15], size: [0.14,0.08,0.05], material: :cloth, tint: [0.17,0.12,0.10]
    part :tail, shape: :oval, mesh: :arm, texture: "monsters/#{texture_set}/tail", at: [0,0.79,-0.77], size: [0.09,0.23,0.16], material: :cloth, tint: color
    [-1,1].each_with_index do |sign,i|
      part :"ear_#{i}", shape: :oval, mesh: :arm, texture: "monsters/#{texture_set}/ear", at: [sign*head[0]*0.85,1.32,0.54], size: [0.15,0.17,0.08], material: :cloth, tint: color
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{texture_set}/eye", at: [sign*head[0]*0.61,1.14,0.89], size: [0.065,0.08,0.045], material: :cloth, tint: [0.11,0.08,0.06]
      [-1,1].each_with_index do |rank,j|
        part :"leg_#{i}_#{j}", shape: :oval, mesh: :arm, texture: "monsters/#{texture_set}/leg", at: [sign*body[0]*0.70,0.43,rank*body[2]*0.60], size: [0.13,0.40,0.14], material: :cloth, tint: color
        part :"hoof_#{i}_#{j}", shape: :oval, mesh: :boot, texture: "monsters/#{texture_set}/hoof", at: [sign*body[0]*0.70,0.12,rank*body[2]*0.60], size: [0.15,0.13,0.18], material: :cloth, tint: [0.22,0.19,0.16]
      end
      if feature == :tusks
        part :"tusk_#{i}", shape: :oval, mesh: :tusk, texture: "monsters/#{texture_set}/tusk", at: [sign*0.27,0.96,0.99], size: [0.09,0.24,0.10], material: :metal, tint: [0.95,0.88,0.71]
      elsif feature == :antlers
        part :"antler_main_#{i}", shape: :oval, mesh: :antler_tine, texture: "monsters/#{texture_set}/antler", at: [sign*0.23,1.65,0.52], size: [0.12,0.45,0.11], material: :cloth, tint: [0.80,0.67,0.46]
        part :"antler_outer_#{i}", shape: :oval, mesh: :antler_tine, texture: "monsters/#{texture_set}/antler", at: [sign*0.40,1.77,0.52], size: [0.18,0.27,0.11], material: :cloth, tint: [0.80,0.67,0.46]
        part :"antler_inner_#{i}", shape: :oval, mesh: :antler_tine, texture: "monsters/#{texture_set}/antler", at: [sign*0.11,1.87,0.58], size: [0.10,0.24,0.10], material: :cloth, tint: [0.80,0.67,0.46]
      else
        part :"horn_#{i}", shape: :oval, mesh: :horn, texture: "monsters/#{texture_set}/horn", at: [sign*0.43,1.36,0.56], size: [0.17,0.30,0.15], material: :metal, tint: [0.86,0.82,0.68]
      end
    end
    if feature == :horns || feature == :shield
      part :hump, shape: :oval, mesh: :torso, texture: "monsters/#{texture_set}/hump", at: [0,1.18,0.18], size: [0.58,0.42,0.54], material: :cloth, tint: color
    end
    if feature == :shield
      part :brow_plate, shape: :oval, mesh: :shield, texture: "monsters/#{texture_set}/brow_plate", at: [0,1.17,0.97], size: [0.43,0.35,0.12], material: :metal, tint: [0.66,0.73,0.82]
      part :back_plate, shape: :oval, mesh: :plate_chest, texture: "monsters/#{texture_set}/back_plate", at: [0,1.03,-0.06], size: [0.66,0.44,0.60], material: :metal, tint: [0.56,0.64,0.73]
    end
  end
end

# Fungal kit: separate stem, cap, spores, arms and feet.
{
  mushroom_sprout: [:gorecap_sprout, [0.59,0.42,0.57], [0.91,0.24,0.19], 0.85],
  mushroom_elder: [:rotcap_elder, [0.82,0.52,0.76], [0.54,0.34,0.73], 1.15]
}.each do |name,(kind,cap,color,height)|
  model name do
    part :stalk, shape: :oval, mesh: :mushroom_stalk, texture: "monsters/#{kind}/stalk", at: [0,height*0.55,0], size: [0.33,height*0.55,0.29], material: :cloth, tint: [0.91,0.82,0.64]
    part :cap, shape: :oval, mesh: :mushroom_cap, texture: "monsters/#{kind}/cap", at: [0,height,0], size: cap, material: :cloth, tint: color
    [-1,1].each_with_index do |sign,i|
      part :"arm_#{i}", shape: :oval, mesh: :arm, texture: "monsters/#{kind}/arm", at: [sign*0.40,height*0.48,0], size: [0.18,0.25,0.17], material: :cloth, tint: [0.87,0.78,0.59]
      part :"foot_#{i}", shape: :oval, mesh: :boot, texture: "monsters/#{kind}/foot", at: [sign*0.18,0.13,0.10], size: [0.17,0.14,0.20], material: :cloth, tint: [0.78,0.66,0.46]
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{kind}/eye", at: [sign*0.13,height*0.65,0.27], size: [0.07,0.09,0.04], material: :cloth, tint: [0.14,0.08,0.10]
      part :"cap_spot_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{kind}/cap_spot", at: [sign*cap[0]*0.45,height+cap[1]*0.66,cap[2]*0.52], size: [0.12,0.06,0.09], material: :cloth, tint: [1,0.87,0.61]
    end
    if name == :mushroom_elder
      part :spore_crown, shape: :oval, mesh: :mushroom_cap, texture: "monsters/#{kind}/spore_crown", at: [0,height+0.42,-0.15], size: [0.32,0.26,0.32], material: :cloth, tint: [0.78,0.48,0.88]
    end
  end
end

# Reptiles and newts reuse independently named tail segments and crest plates.
{
  salamander_model: [:salamander, [0.87,0.34,0.16], :cloth, false],
  glass_lizard_model: [:glass_lizard, [0.42,0.84,0.96], :metal, true],
  prism_newt_model: [:prism_newt, [0.69,0.43,0.92], :metal, true],
  chrome_gecko_model: [:chrome_gecko, [0.74,0.83,0.90], :metal, true]
}.each do |name,(texture_set,color,material,crests)|
  model name do
    part :body, shape: :oval, mesh: :torso, texture: "monsters/#{texture_set}/body", at: [0,0.44,-0.03], size: [0.38,0.29,0.65], material: material, tint: color
    part :head, shape: :oval, mesh: :head, texture: "monsters/#{texture_set}/head", at: [0,0.49,0.54], size: [0.35,0.26,0.36], material: material, tint: color
    part :muzzle, shape: :oval, mesh: :beast_muzzle, texture: "monsters/#{texture_set}/muzzle", at: [0,0.39,0.79], size: [0.27,0.13,0.22], material: material, tint: color
    [-1,1].each_with_index do |sign,i|
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{texture_set}/eye", at: [sign*0.22,0.62,0.75], size: [0.085,0.10,0.06], material: :cloth, tint: [1,0.75,0.18]
      [-1,1].each_with_index do |rank,j|
        part :"leg_#{i}_#{j}", shape: :oval, mesh: :arm, texture: "monsters/#{texture_set}/leg", at: [sign*0.42,0.24,rank*0.37], size: [0.24,0.11,0.13], material: material, tint: color
        part :"foot_#{i}_#{j}", shape: :oval, mesh: :boot, texture: "monsters/#{texture_set}/foot", at: [sign*0.57,0.11,rank*0.37+0.10], size: [0.13,0.10,0.19], material: material, tint: color
      end
    end
    4.times do |i|
      part :"tail_#{i}", shape: :oval, mesh: :arm, texture: "monsters/#{texture_set}/tail", at: [i*0.05,0.36-i*0.05,-0.62-i*0.18], size: [0.16-i*0.025,0.15-i*0.02,0.19], material: material, tint: color
      if crests
        part :"crest_#{i}", shape: :oval, mesh: :reptile_crest, texture: "monsters/#{texture_set}/crest", at: [0,0.76,-0.48+i*0.23], size: [0.08,0.18,0.15], material: :metal, tint: [0.85,0.96,1]
      end
    end
  end
end

# Stone and mechanical constructs share independent hands, limbs and cores.
{
  grudge: [:ceiling_grudge, [0.55,0.57,0.60], [0.94,0.63,0.21], false],
  rust_construct: [:rust_loader, [0.69,0.36,0.19], [0.96,0.72,0.22], true],
  kernel_construct: [:kernel_grudge, [0.39,0.43,0.60], [0.46,0.91,1], true],
  segfault_construct: [:segfault_loader, [0.46,0.36,0.66], [1,0.24,0.62], true]
}.each do |name,(texture_set,stone,energy,machine)|
  model name do
    part :torso, shape: :oval, mesh: :stone_block, texture: "monsters/#{texture_set}/torso", at: [0,0.93,0], size: [0.58,0.61,0.42], material: :metal, tint: stone
    part :head, shape: :oval, mesh: :stone_block, texture: "monsters/#{texture_set}/head", at: [0,1.65,0], size: [0.36,0.34,0.31], material: :metal, tint: stone
    part :core, shape: :oval, mesh: :mechanical_core, texture: "monsters/#{texture_set}/core", at: [0,1.05,0.42], size: [0.24,0.24,0.11], material: :metal, tint: energy
    [-1,1].each_with_index do |sign,i|
      part :"shoulder_#{i}", shape: :oval, mesh: :stone_block, texture: "monsters/#{texture_set}/shoulder", at: [sign*0.63,1.24,0], size: [0.28,0.29,0.29], material: :metal, tint: stone
      part :"arm_#{i}", shape: :oval, mesh: :stone_block, texture: "monsters/#{texture_set}/arm", at: [sign*0.69,0.89,0], size: [0.21,0.34,0.23], material: :metal, tint: stone
      part :"fist_#{i}", shape: :oval, mesh: :rock_fist, texture: "monsters/#{texture_set}/fist", at: [sign*0.75,0.51,0.10], size: [0.30,0.28,0.29], material: :metal, tint: stone
      part :"leg_#{i}", shape: :oval, mesh: :stone_block, texture: "monsters/#{texture_set}/leg", at: [sign*0.25,0.33,0], size: [0.23,0.33,0.25], material: :metal, tint: stone
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{texture_set}/eye", at: [sign*0.13,1.70,0.31], size: [0.085,0.065,0.04], material: :metal, tint: energy
      if machine
        part :"joint_#{i}", shape: :oval, mesh: :mechanical_core, texture: "monsters/#{texture_set}/joint", at: [sign*0.65,1.01,0.21], size: [0.15,0.15,0.09], material: :metal, tint: energy
      end
    end
  end
end

monster_model :bristle_boar, of: :boar
monster_model :antler_stag, of: :stag
monster_model :snowdrift_bison, of: :bison
monster_model :shield_bison, of: :shield_bison
monster_model :gorecap_sprout, of: :mushroom_sprout
monster_model :rotcap_elder, of: :mushroom_elder
monster_model :salamander, of: :salamander_model
monster_model :glass_lizard, of: :glass_lizard_model
monster_model :prism_newt, of: :prism_newt_model
monster_model :chrome_gecko, of: :chrome_gecko_model
monster_model :ceiling_grudge, of: :grudge
monster_model :rust_loader, of: :rust_construct
monster_model :kernel_grudge, of: :kernel_construct
monster_model :segfault_loader, of: :segfault_construct

# Arena recipes: authored landmarks and fixed terrain, with separate formation metadata.
# All coordinates are world units; props remain outside the central combat lanes.

# Prairie lookout: independent upright silhouette and desert-fur maps.
model :meerkat do
  part :body, shape: :oval, mesh: :torso, texture: "monsters/meerkat/body", at: [0,0.68,0], size: [0.28,0.53,0.29], material: :cloth, tint: [0.84,0.69,0.43]
  part :head, shape: :oval, mesh: :head, texture: "monsters/meerkat/head", at: [0,1.21,0.12], size: [0.28,0.26,0.27], material: :cloth, tint: [0.84,0.69,0.43]
  part :muzzle, shape: :oval, mesh: :head, texture: "monsters/meerkat/muzzle", at: [0,1.13,0.34], size: [0.15,0.10,0.15], material: :cloth, tint: [0.95,0.84,0.66]
  part :nose, shape: :oval, mesh: :eye, texture: "monsters/meerkat/nose", at: [0,1.17,0.48], size: [0.06,0.045,0.035], material: :cloth, tint: [0.17,0.12,0.09]
  [-1,1].each_with_index do |sign,i|
    part :"ear_#{i}", shape: :oval, mesh: :head, texture: "monsters/meerkat/ear", at: [sign*0.23,1.39,0.10], size: [0.095,0.10,0.06], material: :cloth, tint: [0.54,0.39,0.25]
    part :"eye_patch_#{i}", shape: :oval, mesh: :eye, texture: "monsters/meerkat/patch", at: [sign*0.13,1.25,0.34], size: [0.105,0.09,0.04], material: :cloth, tint: [0.37,0.25,0.16]
    part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/meerkat/eye", at: [sign*0.13,1.26,0.38], size: [0.05,0.06,0.03], material: :cloth, tint: [0.10,0.07,0.05]
    part :"arm_#{i}", shape: :oval, mesh: :arm, texture: "monsters/meerkat/arm", at: [sign*0.27,0.81,0.15], size: [0.10,0.22,0.10], material: :cloth, tint: [0.84,0.69,0.43]
    part :"paw_#{i}", shape: :oval, mesh: :boot, texture: "monsters/meerkat/paw", at: [sign*0.16,0.13,0.14], size: [0.13,0.13,0.23], material: :cloth, tint: [0.65,0.48,0.30]
  end
  3.times do |i|
    part :"tail_#{i}", shape: :oval, mesh: :arm, texture: "monsters/meerkat/tail", at: [0,0.25-i*0.045,-0.30-i*0.19], size: [0.085-i*0.018,0.075-i*0.015,0.15], material: :cloth, tint: [0.72,0.54,0.32]
  end
end
monster_model :prairie_meerkat, of: :meerkat

# Palette variants retain a shared body plan while adding distinctive markings.
{
  moss_wolf: [:wolf, [0.32,0.70,0.27]],
  rimefang_hare: [:hare, [0.62,0.89,1.0]],
  miasma_toad: [:toad, [0.51,0.24,0.74]],
  sludge_saint: [:slime, [0.67,0.42,0.81]],
  powder_rat: [:mouse, [0.38,0.35,0.32]],
  rifle_hare: [:hare, [0.38,0.48,0.29]],
  trench_wolf: [:wolf, [0.39,0.42,0.34]],
  grenadier_badger: [:badger, [0.45,0.49,0.31]],
  holo_tarantula: [:tarantula, [0.28,0.88,0.95]],
  cache_bat: [:bat, [0.25,0.72,0.83]],
  blue_screen_wisp: [:wisp, [0.18,0.40,1.0]]
}.each do |kind, (base, color)|
  name = :"skin_#{kind}"
  model name do
    instance :skin, of: base, palette: color, texture_prefix: "monsters/#{kind}"
    case kind
    when :sludge_saint
      [-1,1].each_with_index do |sign,i|
        part :"arm_#{i}", shape: :oval, mesh: :arm, texture: "monsters/sludge_saint/arm", at: [sign*0.59,0.39,0.13], size: [0.32,0.16,0.19], material: :ground, tint: [0.69,0.62,0.76]
      end
      5.times do |i|
        angle = i*2*Math::PI/5
        part :"frond_#{i}", shape: :oval, mesh: :reptile_crest, texture: "monsters/sludge_saint/frond", at: [0.37*Math.cos(angle),0.96,0.33*Math.sin(angle)], size: [0.12,0.16,0.13], material: :ground, tint: [0.68,0.82,0.56]
      end
    when :rimefang_hare
      [-1,1].each_with_index do |sign,i|
        part :"fang_#{i}", shape: :oval, mesh: :horn, texture: "monsters/rimefang_hare/fang", at: [sign*0.09,0.51,0.87], size: [0.042,0.088,0.042], material: :metal, tint: [0.78,0.99,1]
      end
    when :rifle_hare
      part :rifle_stock, shape: :oval, mesh: :arm, texture: "monsters/rifle_hare/rifle_stock", at: [0.34,0.61,-0.27], size: [0.11,0.11,0.29], material: :cloth, tint: [0.81,0.71,0.53]
      part :rifle_receiver, shape: :oval, mesh: :stone_block, texture: "monsters/rifle_hare/rifle_receiver", at: [0.34,0.64,0.11], size: [0.08,0.08,0.15], material: :metal, tint: [0.62,0.68,0.66]
      part :rifle_barrel, shape: :oval, mesh: :arm, texture: "monsters/rifle_hare/rifle_barrel", at: [0.34,0.65,0.49], size: [0.048,0.045,0.32], material: :metal, tint: [0.60,0.65,0.63]
    when :trench_wolf
      part :collar, attach_to: :neck, shape: :oval, mesh: :torso, texture: "monsters/trench_wolf/collar", at: [0,0.48,0.44], size: [0.39,0.31,0.13], material: :metal, tint: [0.62,0.65,0.59]
    when :grenadier_badger
      part :satchel, shape: :oval, mesh: :leather_chest, texture: "monsters/grenadier_badger/satchel", at: [0.53,0.56,0.06], size: [0.16,0.28,0.29], material: :cloth, tint: [0.81,0.70,0.54]
    end
  end
  monster_model kind, of: name
end

# Dragonfly: four independently placed wings and a segmented abdomen.
{
  dragonfly_cutter: ["dragonfly", [[0.21,0.68,0.57], [0.22,0.72,0.62], [0.23,0.63,0.58]], [0.64,0.91,0.96], [0.48,0.82,0.91]],
  carrion_dragonfly: ["carrion_dragonfly", [[0.59,0.43,0.58], [0.63,0.45,0.61], [0.56,0.40,0.53]], [0.76,0.58,0.67], [0.61,0.44,0.56]]
}.each do |kind, (texture_set, (thorax_color, head_color, abdomen_color), forewing_color, hindwing_color)|
  model kind do
    part :thorax, shape: :oval, mesh: :torso, texture: "monsters/#{texture_set}/thorax", at: [0,1.02,0.13], size: [0.20,0.23,0.30], material: :cloth, tint: thorax_color
    part :head, shape: :oval, mesh: :head, texture: "monsters/#{texture_set}/head", at: [0,1.13,0.46], size: [0.25,0.21,0.23], material: :cloth, tint: head_color
    4.times do |i|
      part :"abdomen_#{i}", shape: :oval, mesh: :torso, texture: "monsters/#{texture_set}/abdomen", at: [0,0.99,-0.25-i*0.23], size: [0.16-i*0.022,0.14-i*0.017,0.15], material: :cloth, tint: abdomen_color
    end
    [-1,1].each_with_index do |sign,i|
      mesh = sign == -1 ? :wing_left : :wing_right
      part :"forewing_#{i}", shape: :oval, mesh: mesh, texture: "monsters/#{texture_set}/wing_#{i}", at: [sign*0.58,1.13,0.17], size: [0.76,0.19,0.12], material: :cloth, tint: forewing_color
      part :"hindwing_#{i}", shape: :oval, mesh: mesh, texture: "monsters/#{texture_set}/wing_#{i}", at: [sign*0.53,1.10,-0.28], size: [0.69,0.23,0.13], material: :cloth, tint: hindwing_color
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{texture_set}/eye", at: [sign*0.19,1.19,0.61], size: [0.14,0.14,0.09], material: :metal, tint: [0.74,0.95,0.43]
      part :"mandible_#{i}", shape: :oval, mesh: :stinger, texture: "monsters/#{texture_set}/mandible", at: [sign*0.09,1.02,0.66], size: [0.055,0.12,0.07], material: :metal, tint: [0.54,0.63,0.36]
      3.times do |j|
        part :"leg_#{i}_#{j}", shape: :oval, mesh: :arm, texture: "monsters/#{texture_set}/leg", at: [sign*(0.18+j*0.035),0.83,0.28-j*0.17], size: [0.035,0.18,0.045], material: :cloth, tint: [0.25,0.40,0.31]
      end
    end
  end
end
monster_model :dragonfly_cutter, of: :dragonfly_cutter

# Owlshade: broad feathered wings, facial discs and hooked beak.
model :owlshade do
  part :body, shape: :oval, mesh: :torso, texture: "monsters/owlshade/body", at: [0,1.0,0], size: [0.40,0.55,0.32], material: :cloth, tint: [0.36,0.30,0.49]
  part :head, shape: :oval, mesh: :head, texture: "monsters/owlshade/head", at: [0,1.43,0.19], size: [0.37,0.31,0.29], material: :cloth, tint: [0.40,0.33,0.53]
  [-1,1].each_with_index do |sign,i|
    part :"wing_#{i}", shape: :oval, mesh: sign == -1 ? :wing_left : :wing_right, texture: "monsters/owlshade/wing_#{i}", at: [sign*0.54,1.15,-0.1], size: [0.72,0.55,0.15], material: :cloth, tint: [0.44,0.36,0.58]
    part :"disc_#{i}", shape: :oval, mesh: :head, texture: "monsters/owlshade/disc", at: [sign*0.17,1.43,0.43], size: [0.19,0.21,0.075], material: :cloth, tint: [0.73,0.65,0.79]
    part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/owlshade/eye", at: [sign*0.17,1.46,0.51], size: [0.10,0.11,0.045], material: :cloth, tint: [1,0.76,0.24]
    part :"tuft_#{i}", shape: :oval, mesh: :horn, texture: "monsters/owlshade/tuft", at: [sign*0.24,1.72,0.16], size: [0.09,0.17,0.09], material: :cloth, tint: [0.36,0.29,0.48]
    part :"talon_#{i}", shape: :oval, mesh: :boot, texture: "monsters/owlshade/talon", at: [sign*0.17,0.51,0.14], size: [0.12,0.11,0.18], material: :cloth, tint: [0.63,0.48,0.29]
  end
  part :beak, shape: :oval, mesh: :stinger, texture: "monsters/owlshade/beak", at: [0,1.31,0.47], size: [0.08,0.12,0.09], material: :metal, tint: [0.76,0.54,0.24]
  part :tail, shape: :oval, mesh: :arm, texture: "monsters/owlshade/tail", at: [0,0.65,-0.35], size: [0.19,0.28,0.17], material: :cloth, tint: [0.35,0.29,0.48]
end
monster_model :owlshade, of: :owlshade

# Flying insects and birds: narrow or broad bodies, distinct wing palettes.
{
  mosquito_choir: [[0.17,0.22,0.60], [0.53,0.26,0.28], [0.77,0.85,0.72], true],
  mine_canary_revenant: [[0.25,0.36,0.27], [0.72,0.83,0.36], [0.83,0.96,0.64], false],
  smoke_crow: [[0.32,0.44,0.38], [0.18,0.20,0.23], [0.38,0.40,0.48], false]
}.each do |kind,(body,color,wing,insect)|
  texture_set = kind == :mosquito_choir ? "mosquito" : kind
  model kind do
    part :body, shape: :oval, mesh: :torso, texture: "monsters/#{texture_set}/body", at: [0,1.0,0], size: body, material: :cloth, tint: color
    part :head, shape: :oval, mesh: :head, texture: "monsters/#{texture_set}/head", at: [0,1.22,body[2]*0.72], size: [0.24,0.25,0.25], material: :cloth, tint: color
    [-1,1].each_with_index do |sign,i|
      part :"wing_#{i}", shape: :oval, mesh: sign == -1 ? :wing_left : :wing_right, texture: "monsters/#{texture_set}/wing_#{i}", at: [sign*0.54,1.15,-0.1], size: [0.72,insect ? 0.24 : 0.55,0.15], material: :cloth, tint: wing
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{texture_set}/eye", at: [sign*0.15,1.28,body[2]*0.72+0.20], size: [0.09,0.11,0.06], material: :metal, tint: [1,0.76,0.24]
    end
    beak_map = insect ? "proboscis" : "beak"
    part :beak, shape: :oval, mesh: :stinger, texture: "monsters/#{texture_set}/#{beak_map}", at: [0,1.12,body[2]*0.72+0.27], size: [0.09,insect ? 0.33 : 0.15,0.13], material: :metal, tint: [0.87,0.67,0.30]
    unless insect
      part :tail, shape: :oval, mesh: :arm, texture: "monsters/#{kind}/tail", at: [0,0.83,-0.37], size: [0.16,0.16,0.32], material: :cloth, tint: wing
      [-1,1].each_with_index do |sign,i|
        part :"talon_#{i}", shape: :oval, mesh: :boot, texture: "monsters/#{kind}/talon", at: [sign*0.14,0.66,0.12], size: [0.09,0.10,0.14], material: :cloth, tint: [0.68,0.61,0.42]
      end
    end
  end
end
%i[mosquito_choir carrion_dragonfly mine_canary_revenant smoke_crow].each do |kind|
  monster_model kind, of: kind
end

# Upright beasts, imps and goblins have independent fur, equipment and claws.
{
  yeti: [[0.67,0.77,0.46], [0.78,0.86,0.91], [0.35,0.59,0.78]],
  orbital_yeti: [[0.72,0.81,0.50], [0.35,0.46,0.65], [0.40,0.94,1]],
  stormtick_imp: [[0.35,0.48,0.30], [0.60,0.30,0.78], [1,0.83,0.21]],
  fork_bomb_imp: [[0.40,0.50,0.33], [0.24,0.35,0.45], [1,0.27,0.64]],
  pickaxe_goblin: [[0.42,0.52,0.34], [0.43,0.65,0.25], [0.75,0.78,0.84]],
  visitor_herald: [[0.65,0.82,0.46], [0.22,0.19,0.36], [0.94,0.72,0.31]]
}.each do |kind,(body,color,accent)|
  model kind do
    part :body, shape: :oval, mesh: :torso, texture: "monsters/#{kind}/body", at: [0,0.87,0], size: body, material: :cloth, tint: color
    part :head, shape: :oval, mesh: :head, texture: "monsters/#{kind}/head", at: [0,1.58,0.08], size: [body[0]*0.75,0.36,0.34], material: :cloth, tint: color
    [-1,1].each_with_index do |sign,i|
      part :"arm_#{i}", shape: :oval, mesh: :arm, texture: "monsters/#{kind}/arm", at: [sign*(body[0]+0.14),0.86,0], size: [0.23,0.52,0.24], material: :cloth, tint: color
      part :"fist_#{i}", shape: :oval, mesh: :rock_fist, texture: "monsters/#{kind}/fist", at: [sign*(body[0]+0.17),0.37,0.12], size: [0.23,0.24,0.24], material: :metal, tint: accent
      part :"foot_#{i}", shape: :oval, mesh: :boot, texture: "monsters/#{kind}/foot", at: [sign*0.28,0.17,0.08], size: [0.24,0.22,0.30], material: :cloth, tint: color
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{kind}/eye", at: [sign*0.17,1.64,0.39], size: [0.08,0.10,0.05], material: :metal, tint: accent
      part :"horn_#{i}", shape: :oval, mesh: :horn, texture: "monsters/#{kind}/horn", at: [sign*0.24,1.94,0.06], size: [0.15,0.27,0.13], material: :metal, tint: accent
    end
    part :chest_core, shape: :oval, mesh: :focus, texture: "monsters/#{kind}/chest_core", at: [0,0.96,body[2]], size: [0.19,0.25,0.10], material: :metal, tint: accent
    if kind == :pickaxe_goblin
      part :helmet, shape: :oval, mesh: :helmet, texture: "monsters/pickaxe_goblin/helmet", at: [0,1.90,0.05], size: [0.34,0.21,0.38], material: :metal, tint: [0.77,0.81,0.81]
      part :pick_handle, shape: :oval, mesh: :staff, texture: "monsters/#{kind}/pick_handle", at: [0.75,0.95,0.12], size: [0.10,0.82,0.10], material: :cloth, tint: [0.64,0.43,0.23]
      part :pick_head, shape: :oval, mesh: :axe_head, texture: "monsters/#{kind}/pick_head", at: [0.75,1.65,0.12], size: [0.42,0.20,0.14], material: :metal, tint: accent
    elsif kind == :orbital_yeti
      part :helmet, shape: :oval, mesh: :helmet, texture: "monsters/orbital_yeti/helmet", at: [0,1.96,0.06], size: [0.56,0.28,0.43], material: :metal, tint: [0.73,0.80,0.93]
      part :visor, shape: :oval, mesh: :eye, texture: "monsters/orbital_yeti/visor", at: [0,1.75,0.39], size: [0.39,0.13,0.095], material: :metal, tint: [0.58,0.81,0.92]
    elsif kind == :visitor_herald
      part :mantle, shape: :oval, mesh: :cape, texture: "monsters/visitor_herald/mantle", at: [0,1.13,-0.37], size: [0.67,0.57,0.23], material: :cloth, tint: [0.52,0.42,0.69]
    end
  end
  monster_model kind, of: kind
end

# Serpentine and aquatic kit with a curved chain of individually named segments.
{
  berg_wyrm: [[0.48,0.79,1], 0.30],
  packet_snake: [[0.25,0.92,0.72], 0.23],
  bilge_eel: [[0.35,0.48,0.28], 0.23],
  swordfish_duelist: [[0.43,0.69,0.90], 0.29],
  narwhal_gunner: [[0.63,0.76,0.86], 0.38]
}.each do |kind,(color,radius)|
  model kind do
    7.times do |i|
      scale = 1.0-i*0.075
      body_width = radius*scale
      body_width *= 1.20 if kind == :narwhal_gunner
      part :"segment_#{i}", shape: :oval, mesh: :torso, texture: "monsters/#{kind}/segment", at: [0.25*Math.sin(i*0.8),0.64+0.18*Math.sin(i*0.7),0.48-i*0.23], size: [body_width,radius*scale,0.25], material: :metal, tint: color
    end
    part :head, shape: :oval, mesh: :head, texture: "monsters/#{kind}/head", at: [0,0.88,0.68], size: [radius*1.15,radius,0.32], material: :cloth, tint: color
    [-1,1].each_with_index do |sign,i|
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{kind}/eye", at: [sign*radius*0.7,0.97,0.93], size: [0.07,0.09,0.06], material: :metal, tint: [1,0.63,0.22]
      part :"fin_#{i}", shape: :oval, mesh: sign == -1 ? :wing_left : :wing_right, texture: "monsters/#{kind}/fin_#{i}", at: [sign*0.39,0.63,0.06], size: [0.36,0.23,0.12], material: :cloth, tint: color
    end
    part :snout, shape: :oval, mesh: :horn, texture: "monsters/#{kind}/snout", at: [0,0.88,1.06], size: [0.10,0.12,kind == :swordfish_duelist || kind == :narwhal_gunner ? 0.58 : 0.19], material: :metal, tint: [0.88,0.92,1]
    if kind == :swordfish_duelist
      part :dorsal, shape: :oval, mesh: :reptile_crest, texture: "monsters/swordfish_duelist/dorsal", at: [0,1.04,0.12], size: [0.075,0.29,0.34], material: :cloth, tint: [0.46,0.74,0.88]
      [-1,1].each_with_index do |sign,i|
        part :"tail_#{i}", shape: :oval, mesh: sign == -1 ? :wing_left : :wing_right, texture: "monsters/swordfish_duelist/tail_#{i}", at: [sign*0.19,0.49,-1.04], size: [0.31,0.19,0.085], material: :cloth, tint: [0.46,0.74,0.88]
      end
    elsif kind == :narwhal_gunner
      part :scope, shape: :oval, mesh: :mechanical_core, texture: "monsters/narwhal_gunner/scope", at: [0.32,0.98,0.82], size: [0.12,0.12,0.23], material: :metal, tint: [0.75,0.81,0.84]
    end
  end
  monster_model kind, of: kind
end

{
  deck_kraken: [0.49,0.28,0.61],
  null_kraken: [0.29,0.15,0.60]
}.each do |kind,color|
  model kind do
    part :mantle, shape: :oval, mesh: :head, texture: "monsters/#{kind}/mantle", at: [0,1.0,0], size: [0.55,0.64,0.52], material: :cloth, tint: color
    8.times do |i|
      a = i*Math::PI/4
      3.times do |j|
        radius = 0.35+j*0.25
        part :"tentacle_#{i}_#{j}", shape: :oval, mesh: :arm, texture: "monsters/#{kind}/tentacle", at: [Math.cos(a)*radius,0.58-j*0.17,Math.sin(a)*radius], size: [0.20-j*0.035,0.22,0.20-j*0.035], material: :cloth, tint: color
      end
    end
    [-1,1].each_with_index do |sign,i|
      part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/#{kind}/eye", at: [sign*0.22,1.12,0.47], size: [0.13,0.16,0.06], material: :metal, tint: [0.95,0.58,1]
    end
  end
  monster_model kind, of: kind
end

model :drill_beetle do
  part :body, shape: :oval, mesh: :torso, texture: "monsters/drill_beetle/body", at: [0,0.47,-0.19], size: [0.45,0.34,0.61], material: :cloth, tint: [0.87,0.72,0.57]
  part :head, shape: :oval, mesh: :head, texture: "monsters/drill_beetle/head", at: [0,0.44,0.42], size: [0.31,0.24,0.29], material: :cloth, tint: [0.78,0.67,0.57]
  part :seam, shape: :oval, mesh: :arm, texture: "monsters/drill_beetle/seam", at: [0,0.76,-0.26], size: [0.052,0.09,0.47], material: :metal, tint: [0.72,0.68,0.60]
  [-1,1].each_with_index do |sign,i|
    part :"shell_#{i}", shape: :oval, mesh: :head, texture: "monsters/drill_beetle/shell", at: [sign*0.23,0.59,-0.23], size: [0.26,0.27,0.56], material: :metal, tint: [0.90,0.73,0.51]
    part :"eye_#{i}", shape: :oval, mesh: :eye, texture: "monsters/drill_beetle/eye", at: [sign*0.17,0.53,0.65], size: [0.075,0.09,0.06], material: :metal, tint: [1,0.85,0.63]
    3.times do |j|
      z = -0.47+j*0.31
      part :"leg_#{i}_#{j}", shape: :oval, mesh: :arm, texture: "monsters/drill_beetle/leg", at: [sign*0.48,0.36,z], size: [0.25,0.08,0.09], material: :cloth, tint: [0.78,0.66,0.54]
      part :"foot_#{i}_#{j}", shape: :oval, mesh: :boot, texture: "monsters/drill_beetle/foot", at: [sign*0.68,0.17,z], size: [0.11,0.20,0.12], material: :metal, tint: [0.78,0.73,0.64]
    end
  end
  part :drill, shape: :oval, mesh: :beetle_drill, texture: "monsters/drill_beetle/drill", at: [0,0.54,0.88], size: [0.21,0.20,0.45], material: :metal, tint: [0.75,0.81,0.89]
end
monster_model :drill_beetle, of: :drill_beetle

model :neon_orchid do
  part :stem, shape: :oval, mesh: :arm, texture: "monsters/neon_orchid/stem", at: [0,0.65,0], size: [0.15,0.65,0.15], material: :cloth, tint: [0.23,0.73,0.48]
  6.times do |i|
    a = i*Math::PI/3
    part :"petal_#{i}", shape: :oval, mesh: :head, texture: "monsters/neon_orchid/petal", at: [0.43*Math.cos(a),1.38+0.43*Math.sin(a),0], size: [0.31,0.31,0.16], material: :metal, tint: [0.85,0.24,0.82]
  end
  [-1,1].each_with_index do |sign,i|
    part :"root_#{i}", shape: :oval, mesh: :arm, texture: "monsters/neon_orchid/root", at: [sign*0.18,0.16,0.06], size: [0.28,0.09,0.22], material: :cloth, tint: [0.42,0.78,0.62]
  end
  part :core, shape: :oval, mesh: :focus, texture: "monsters/neon_orchid/core", at: [0,1.38,0.20], size: [0.26,0.26,0.24], material: :metal, tint: [0.43,1,0.65]
end
monster_model :neon_orchid, of: :neon_orchid

model :starfire_anomaly do
  part :core, shape: :oval, mesh: :focus, texture: "monsters/starfire_anomaly/core", at: [0,1.12,0], size: [0.43,0.43,0.43], material: :metal, tint: [1,0.72,0.30]
  12.times do |i|
    a = i*Math::PI/6
    part :"satellite_#{i}", shape: :oval, mesh: :focus, texture: "monsters/starfire_anomaly/#{i.even? ? "ember" : "ion"}", at: [0.77*Math.cos(a),1.12+0.64*Math.sin(a),0.25*Math.sin(a*2)], size: [0.12,0.17,0.12], material: :metal, tint: i.even? ? [1,0.34,0.17] : [0.42,0.65,1]
  end
end
monster_model :starfire_anomaly, of: :starfire_anomaly

model :monolith do
  part :base, shape: :box, at: [0,0,0], size: [1.4,0.35,1.4], material: :metal, tint: [0.48,0.47,0.44]
  part :pillar, shape: :box, at: [0,0.35,0], size: [0.85,2.2,0.85], material: :metal, tint: [0.65,0.62,0.55]
end
model :reeds do
  [-1,0,1].each do |i|
    part :"stem_#{i+1}", shape: :oval, at: [i*0.22,0.55,0], size: [0.08,0.65,0.09], material: :ground, tint: [0.52,0.66,0.26]
  end
end
model :crystal do
  part :base, shape: :oval, at: [0,0.25,0], size: [0.8,0.4,0.65], material: :metal, tint: [0.26,0.30,0.46]
  part :spire, shape: :oval, at: [0,1.1,0], size: [0.35,1.1,0.32], material: :metal, tint: [0.34,0.79,0.95]
  part :shard, shape: :oval, at: [0.5,0.65,0.15], size: [0.22,0.65,0.24], material: :metal, tint: [0.62,0.42,0.95]
end
model :cactus do
  part :stem, shape: :oval, at: [0,1,0], size: [0.25,1.1,0.25], material: :ground, tint: [0.38,0.57,0.29]
  part :arm, shape: :oval, at: [0.42,0.9,0], size: [0.4,0.14,0.14], material: :ground, tint: [0.38,0.57,0.29]
  part :tip, shape: :oval, at: [0.7,1.2,0], size: [0.14,0.42,0.14], material: :ground, tint: [0.38,0.57,0.29]
end
%w[woodland plains murky_swamp caves desert later_cycles].each do |catalog|
  creature_catalog(File.expand_path("../animation/#{catalog}.rb", __dir__))
end

animation_catalog(File.expand_path("../animation/clips.rb", __dir__))
animation_catalog(File.expand_path("../animation/actions.rb", __dir__))

scene :woodland_clearing do
  formation
  part :terrain, shape: :plane, at: [0,0,0], size: [14,1,14], material: :ground, repeat: 7
  [[-6.1,-4.5],[-5.8,2.0],[-7.1,7.8],[-4.7,12.0],
   [6.0,-1.0],[7.2,4.8],[5.4,10.5],[9.0,15.0]].each_with_index do |(x,z),i|
    facing = x.positive? ? -1 : 1
    instance :"tree_#{i}", of: :oak, at: [x,0,z], facing: facing
    instance :"rock_#{i}", of: :rock, at: [x-0.65*facing,0,z+0.65], facing: facing if i % 3 != 1
  end
end

# Distinct fixed landmark arrangements, using a shared prototype prop kit.
{
  woodland_ancient_grove: [[0.55,0.77,0.42], :oak, :rock, 1.0, 1.0, [-5,-2,1,4]],
  woodland_overgrown_ruins: [[0.55,0.67,0.43], :monolith, :oak, 0.85, 1.0, [-5,0,5]],
  plains_open_grassland: [[0.81,0.87,0.48], :reeds, :rock, 1.0, 1.0, [-5,-1,4]],
  plains_standing_stones: [[0.75,0.78,0.43], :monolith, :rock, 1.0, 1.0, [-4,0,4]],
  plains_narrow_ravine: [[0.68,0.60,0.41], :rock, :monolith, 0.65, 0.85, [-5,-2,1,4]],
  swamp_sunken_causeway: [[0.32,0.46,0.34], :monolith, :reeds, 0.8, 1.0, [-5,-2,2,5]],
  swamp_rotwood_hollow: [[0.35,0.48,0.29], :oak, :reeds, 1.0, 1.0, [-4,0,4]],
  swamp_bog_islands: [[0.29,0.43,0.39], :reeds, :rock, 0.85, 0.9, [-5,-1,3]],
  caves_crystal_cavern: [[0.35,0.39,0.49], :crystal, :rock, 1.0, 1.0, [-5,-2,2,5]],
  caves_fungal_grotto: [[0.40,0.36,0.49], :mushroom_elder, :crystal, 1.0, 1.0, [-4,0,4]],
  caves_underground_chasm: [[0.32,0.33,0.37], :rock, :crystal, 0.65, 0.85, [-5,-2,1,4]],
  desert_dune_basin: [[0.95,0.75,0.45], :cactus, :rock, 1.0, 1.0, [-5,0,5]],
  desert_buried_temple: [[0.86,0.67,0.43], :monolith, :cactus, 1.0, 1.0, [-4,0,4]],
  desert_rocky_canyon: [[0.82,0.53,0.36], :rock, :monolith, 0.8, 0.9, [-5,-2,1,4]]
}.each do |name,(tint,landmark,detail,width,depth,rows)|
  scene name do
    formation width: width, depth: depth
    part :terrain, shape: :plane, at: [0,0,0], size: [14,1,14], material: :ground, repeat: 7, tint: tint
    # Content-only seeded variation: independent sides, gaps, staggered depth,
    # and a rotated landmark/detail cluster on the right. Never use combat RNG.
    random = Random.new(name.to_s.each_byte.reduce(0) { |hash,byte| (hash*31+byte) & 0xffffffff })
    [-1,1].each_with_index do |side,side_index|
      facing = -side
      slots = rows + [8,12,17]
      gap = random.rand(rows.length)
      slots.each_with_index do |z,row|
        next if row == gap || (row >= rows.length && random.rand < 0.22)
        x = side*(5.8 + random.rand*1.8 + [z-6,0].max*0.22)
        depth_z = z + random.rand(-0.85..0.85)
        instance :"landmark_#{side_index}_#{row}", of: landmark, at: [x,0,depth_z], facing: facing
        if (landmark == :cactus && detail == :rock) || random.rand < 0.70
          instance :"detail_#{side_index}_#{row}", of: detail,
            at: [x+0.95*facing,0,depth_z+0.6*facing], facing: facing
        end
      end
    end
  end
end

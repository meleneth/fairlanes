# frozen_string_literal: true

meshes = asset_tree :mesh, "meshes", extension: ".obj"
textures = asset_tree :texture, "textures", extension: ".png"
asset :texture, "materials/cloth", source: "materials/cloth.png"
asset :texture, "materials/metal", source: "materials/metal.png"

asset_set :battlefield, includes: meshes + textures + %w[
  model:chibi:chibi model:chibi:gear_variants model:chibi:hero_details
  set:chibi:character_textures
  model:environments:oak model:environments:rock model:environments:monolith
  model:environments:reeds model:environments:crystal model:environments:cactus
  texture:environments:materials/ground texture:materials/cloth texture:materials/metal
]

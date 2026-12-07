# frozen_string_literal: true

require "minitest/autorun"
require "digest"
require_relative "battlefield_codegen"
$LOAD_PATH.unshift(File.expand_path("../ruby/fairlanes_content/lib", __dir__))
require "fairlanes_content"

class BattlefieldAssetRepositoriesTest < Minitest::Test
  def setup
    @assets = BattlefieldAssetSources.new
  end

  def test_chibi_parts_resolve_through_the_exported_model_closure
    model = @assets.find("chibi:chibi", :model)
    closure = @assets.graph.closure(model)
    %w[mesh:chibi_fantasy/sword texture:chibi_fantasy/characters/parts/sword
       rig:chibi_fantasy/humanoid animation:chibi_fantasy/humanoid_hit].each do |id|
      assert_includes closure, id
    end
    assert_operator @assets.read_mesh(:sword).size, :>, 0
    assert File.file?(@assets.path("texture", "characters/parts/sword"))
    definition = @assets.graph.models.fetch(model)
    sword = definition.fetch(:parts).to_h.fetch(:sword)
    assert_equal :weapon, sword.fetch(:attach_to)
    rig = definition.fetch(:rig)
    assert_equal :right_hand, @assets.graph.rigs.fetch(rig).last.fetch(:weapon).first
    clip, = @assets.graph.clips_for(rig).fetch(:humanoid_hit)
    assert clip.additive?
    refute_empty clip.mask
  end

  def test_environment_and_local_assets_are_in_the_same_graph
    assert_equal "model:fantasy_environments/oak", @assets.find("environments:oak", :model)
    assert_equal "texture:fantasy_environments/materials/ground",
                 @assets.find("environments:materials/ground", :texture)
    wolf = @assets.find("creatures:wolf", :model)
    closure = @assets.graph.closure(wolf)
    %w[mesh:fantasy_creatures/wolf_muzzle mesh:chibi_fantasy/torso
       texture:fantasy_creatures/monsters/wolf/muzzle rig:fantasy_creatures/wolf
       animation:fantasy_creatures/quadruped_claw].each do |id|
      assert_includes closure, id
    end
    assert_equal 1, @assets.graph.manifest[:assets].count { |asset| asset[:id] == "mesh:chibi_fantasy/torso" }
    assert_equal @assets.path("texture", "materials/ground"), @assets.texture_inputs[:materials].fetch("ground")
    assert File.file?(@assets.texture_inputs[:atlas].fetch("effects/haste"))
  end

  def test_all_environment_models_and_arenas_have_cooked_meshes
    input = File.expand_path("../assets/mobile/battlefield.rb", __dir__)
    compiler = BattlefieldCompiler.load_asset(input)
    models = compiler.preview_models
    %w[oak rock monolith reeds crystal cactus].each do |name|
      parts = models.fetch("model/#{name}")
      refute_empty parts
      parts.each do |part|
        refute_nil part.fetch(:mesh), "#{name}/#{part.fetch(:id)}"
        refute_empty @assets.read_mesh(part.fetch(:mesh))
      end
    end
    arenas = models.select { |name, _| name.start_with?("arena/") }
    assert_equal 15, arenas.size
    arenas.each do |name, parts|
      parts.each do |part|
        next if part.fetch(:shape) == "plane"
        refute_nil part.fetch(:mesh), "#{name}/#{part.fetch(:id)}"
      end
    end
  end

  def test_generated_outputs_are_deterministic_and_match_pre_extraction_assets
    input = File.expand_path("../assets/mobile/battlefield.rb", __dir__)
    models = BattlefieldCompiler.load_asset(input).generate
    compiler = BattlefieldCompiler.load_asset(input, rig_only: true)
    assert_equal models, BattlefieldCompiler.load_asset(input).generate

    # Capture evaluated data with stable top-level ordering. Part order,
    # attachment transforms and part-to-texture assignments are significant.
    baseline = {
      models: "2c8523aa6974c4d26d3a9a76b30f6baa9a068fc817a1e85433219d5da8410126",
      model_rigs: "66b6427b318fd10ca58eeec1ad533486e7e27eeeb3e732f35f91019bed3491e8",
      monster_models: "772b9b3b4a02ab9b1b5a6b962f87f0e9bdd81d977ab9f5f576ba09157d1793d9",
      scenes: "ef0ac515c893ca7705e7c51075626d3379667b612dd42a45acbea4d2f822b900",
      formations: "ce54bb39ed62dcd2b3e5b0c40072dff89b21f87173f4e2a1e633aec7bed96a04"
    }
    baseline.each do |field, hash|
      assert_equal hash, semantic_digest(compiler.instance_variable_get(:"@#{field}")), field.to_s
    end
    meshes = @assets.mesh_keys.to_h { |key| [key, @assets.read_mesh(key)] }
    textures = @assets.texture_inputs.transform_values do |paths|
      paths.transform_values { |path| Digest::SHA256.file(path).hexdigest }
    end
    assert_equal "db15e210dbf223d5b5ebb454768a70318449f4bdfaa492c0b0f2e9a3a84b656a", semantic_digest(meshes)
    assert_equal "dc30d08bc1361601478abd4a953f7b7a3a83a37e346d821d29c42b259720f313", semantic_digest(textures)
    assert_equal "d8b0842c9549ab4414b7374f0e71b554dddf59e1fc5c98c389eb3fc70562fbc6",
                 Digest::SHA256.hexdigest(compiler.generate_rigs)
    declarations = File.expand_path("fairlanes_content_declarations.rb", __dir__)
    content = FairlanesContent::DeclarationSet.load_file(declarations)
    assert_equal "568b5a1e65e9b16113ef276a38bc4607c9a53b75331a0b1b6fb097895752b29b",
                 Digest::SHA256.hexdigest(compiler.generate_actions(content))
  end

  private

  def semantic_digest(value)
    Digest::SHA256.hexdigest(JSON.generate(normalize_numbers(value.sort.to_h)))
  end

  def normalize_numbers(value)
    case value
    when Hash then value.transform_values { |entry| normalize_numbers(entry) }
    when Array then value.map { |entry| normalize_numbers(entry) }
    when Integer then value.to_f
    else value
    end
  end
end

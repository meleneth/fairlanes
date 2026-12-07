# frozen_string_literal: true

require "minitest/autorun"
require "digest"
require_relative "battlefield_codegen"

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
    assert_equal "mesh:fairlanes/wolf_muzzle", @assets.find("local:wolf_muzzle", :mesh)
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

  def test_generated_outputs_are_deterministic_and_rigs_match_pre_extraction_assets
    input = File.expand_path("../assets/mobile/battlefield.rb", __dir__)
    models = BattlefieldCompiler.load_asset(input).generate
    rigs = BattlefieldCompiler.load_asset(input, rig_only: true).generate_rigs
    assert_equal models, BattlefieldCompiler.load_asset(input).generate
    assert_equal "d8b0842c9549ab4414b7374f0e71b554dddf59e1fc5c98c389eb3fc70562fbc6", Digest::SHA256.hexdigest(rigs)
  end
end

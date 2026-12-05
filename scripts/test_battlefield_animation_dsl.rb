# frozen_string_literal: true
require 'minitest/autorun'
require_relative 'battlefield_codegen'
$LOAD_PATH.unshift(File.expand_path('../ruby/fairlanes_content/lib', __dir__))
require 'fairlanes_content'

class BattlefieldAnimationTest < Minitest::Test
  def compiler(source)
    BattlefieldCompiler.new.instance_eval(source + "\nself")
  end

  def reject(message, source)
    error = assert_raises(ArgumentError) { compiler(source) }
    assert_match(message, error.message)
  end

  FAMILY = <<~DSL
    skeleton :figure do
      bone :root, translation: [0, 1, 0], rotation: [0, 90, 0]
      mirror :left, :right do
        bone :arm, parent: :root, translation: [-2, 0, 0], rotation: [20, 30, 40]
        bone :hand, parent: :arm, translation: [-1, 0, 0]
      end
      socket :weapon, bone: :right_hand, translation: [0, 0, 1]
    end
  DSL
  MODEL = <<~DSL
    model :test_model do
      skeleton :figure, proportions: { root: { translation: [0, 2, 0] } }
      part :blade, shape: :box, at: [1, 2, 3], size: [1, 1, 1], material: :metal, attach_to: :weapon,
           offset: { translation: [0, 0, 0.5] }
    end
    scene :room do
      formation
      part :floor, shape: :box, at: [0, 0, 0], size: [1, 1, 1], material: :ground
    end
  DSL

  def test_mirror_rest_pose_variant_and_deterministic_data
    expected = compiler(FAMILY + MODEL)
    assert_equal expected.generate_rigs, compiler(FAMILY + MODEL).generate_rigs
    assert_match(/root - 0.0 2.0 0.0 0.0 0.707/, expected.generate_rigs)
    assert_match(/right_arm root 2.0 0.0 0.0/, expected.generate_rigs)
    assert_match(/right_hand right_arm 1.0 0.0 0.0/, expected.generate_rigs)
    assert_match(/weapon right_hand 0.0 0.0 1.0/, expected.generate_rigs)
    assert_match(/test_model_rig = "test_model"/, expected.generate)
    assert_match(/"weapon", \{0.00000000f, 0.00000000f, 0.50000000f/, expected.generate)
    assert_equal BattlefieldAnimation.quaternion([20, -30, -40]),
                 BattlefieldAnimation.quaternion([20, 30, 40]).zip([1, -1, -1, 1]).map { |v, sign| v * sign }
  end

  def test_invalid_skeletons
    { 'bone :one, parent: :missing' => /test\/one: missing parent missing/,
      'bone :one, parent: :two; bone :two, parent: :one' => /test.*cyclic/,
      'bone :one; bone :one' => /test\/one: duplicate/,
      'bone :one; bone :two' => /test: expected one root/,
      'bone :one; socket :bad, bone: :two' => /test\/socket bad: invalid/,
      'bone :one, scale: [0, 1, 1]' => /test\/one\/scale/,
      'bone :one, translation: [Float::NAN, 0, 0]' => /test\/one\/translation/
    }.each { |definition, message| reject(message, "skeleton :test do; #{definition}; end") }
  end

  def test_invalid_attachments_and_animations
    reject(/test_model\/blade: invalid attachment/, FAMILY + MODEL.sub(':weapon', ':missing'))
    reject(/test_model\/missing: unknown proportions/, FAMILY + MODEL.sub('root:', 'missing:'))
    reject(/animation invalid: unknown skeleton/, 'animation(:invalid, skeleton: :missing, duration: 200) {}')
    reject(/invalid track or mask joint tail/, FAMILY + <<~DSL)
      animation :invalid, skeleton: :figure, duration: 200 do
        track(:tail) { keyframe 0, rotation: [0, 1, 2] }
      end
    DSL
    {'100; keyframe 80' => /non-monotonic/, '201' => /outside clip/, '-1' => /outside clip/}.each do |times, error|
      keys = times.gsub(';', ', translation: [0, 0, 0];')
      reject(error, FAMILY + <<~DSL)
        animation :invalid, skeleton: :figure, duration: 200 do
          track(:root) { keyframe #{keys}, rotation: [0, 1, 2] }
        end
      DSL
    end
  end

  def test_only_topology_compatible_models_can_reuse_bindings
    reject(/test_model\/blade: missing attachment/, FAMILY + MODEL.sub(
      "  skeleton :figure, proportions: { root: { translation: [0, 2, 0] } }\n", "").sub(
      "material: :metal, attach_to: :weapon,\n       offset: { translation: [0, 0, 0.5] }",
      "material: :metal\n  skeleton :figure"))
    reject(/other: incompatible instance skeleton for test_model/, FAMILY + MODEL + <<~DSL)
      skeleton(:animal) { bone :root }
      model :other do
        skeleton :animal
        instance :copy, of: :test_model
      end
    DSL
    compatible = compiler(FAMILY + MODEL + <<~DSL)
      model :other do
        skeleton :figure, proportions: { root: { translation: [0, 3, 0] } }
        instance :copy, of: :test_model
      end
      animation :gesture, skeleton: :figure, duration: 400 do
        track(:right_hand) { keyframe 100, rotation: [0, 50, 0] }
      end
    DSL
    assert_match(/other_rig = "other"/, compatible.generate)
    assert_equal 2, compatible.generate_rigs.scan(/^gesture - base /).size
  end

  def test_production_exports_shared_wolf_and_humanoid_assets
    source = File.expand_path('../assets/mobile/scenes/woodland.rb', __dir__)
    meshes = File.expand_path('../meshes', File.dirname(source))
    load_definitions = lambda do
      compiled = BattlefieldCompiler.new(meshes, rig_only: true)
      compiled.instance_eval(File.read(source), source)
      compiled.generate_rigs
    end
    definitions = load_definitions.call
    assert_equal definitions, load_definitions.call
    assert_match(/^fairlanes_rigs 1 [0-9]+$/, definitions)
    assert_equal 1, definitions.scan(/^wolf [0-9]+ /).size
    assert_match(/^quadruped_lunge attack base /, definitions)
    assert_match(/^humanoid_hit hit impact /, definitions)
  end

  def production_content
    FairlanesContent::DeclarationSet.load_file(File.expand_path('fairlanes_content_declarations.rb', __dir__))
  end

  def production_compiler
    path = File.expand_path('../assets/mobile/scenes/woodland.rb', __dir__)
    compiled = BattlefieldCompiler.new(File.expand_path('../meshes', File.dirname(path)), rig_only: true)
    compiled.instance_eval(File.read(path), path)
    compiled
  end

  def test_all_declared_models_sockets_and_actions_are_bound
    content = production_content
    compiled = production_compiler
    hero, monsters = compiled.animation_coverage(content)
    assert_equal content.skills.size, hero.size
    assert_equal content.monsters.size, monsters.size

    assert_equal [:attack, :gel_attack], monsters.fetch(:mire_squish).fetch(:squish)
    assert_equal [:attack, :spider_tarantula_pounce], monsters.fetch(:tarantula_nomad).fetch(:bite)
    assert_equal [:ranged, :scorpion_ranged], monsters.fetch(:sand_scorpion).fetch(:venom_needle)
    assert_equal [:guard, :snail_guard], monsters.fetch(:bog_snail).fetch(:shell_guard)
    assert_equal [:support, :snail_support], monsters.fetch(:snail_lantern).fetch(:mercyburst)
    assert_equal [:cast, :drake_cast], monsters.fetch(:fire_drake).fetch(:flame_wave)
    assert_equal [:observe, :drake_observe], monsters.fetch(:fire_drake).fetch(:observe)
    assert_equal [:attack, :boar_attack], monsters.fetch(:bristle_boar).fetch(:bumper_rush)
    assert_equal [:attack, :quadruped_claw], monsters.fetch(:grass_wolf).fetch(:claw)
    assert_equal [:ranged, :humanoid_ranged], hero.fetch(:laser_sweep)
    assert_equal [:cast, :humanoid_cast], hero.fetch(:frost_fan)

    matrix = File.read(File.expand_path('../docs/animation-coverage.md', __dir__))
    content.monsters.each do |monster|
      assert_match(/\| #{monster.id} \| [a-z_]+ \| .*? \| [^|]+ \| [a-z_]+ \|/, matrix)
    end
    assert_equal compiled.generate_actions(content), production_compiler.generate_actions(content)
  end

  def test_new_skill_and_missing_rig_fail_coverage
    content = production_content
    skill = content.skills.first.dup
    skill.id = :new_action
    content = Struct.new(:skills, :monsters).new(content.skills + [skill], content.monsters)
    assert_match(/missing new_action/, assert_raises(ArgumentError) {
      production_compiler.animation_coverage(content)
    }.message)

    compiled = production_compiler
    compiled.instance_variable_get(:@model_rigs).delete(:scorpion)
    assert_match(/model scorpion: no animation rig/, assert_raises(ArgumentError) {
      compiled.animation_coverage(production_content)
    }.message)
  end

  def test_action_cannot_route_to_an_incompatible_skeleton
    compiled = production_compiler
    compiled.monster_motion([:field_mouse], [:thump], :quadruped_lunge)
    assert_match(/mouse: incompatible action clip quadruped_lunge/, assert_raises(ArgumentError) {
      compiled.animation_coverage(production_content)
    }.message)
  end

  def test_sparse_additive_and_base_channels
    rig = BattlefieldAnimation::Skeleton.new(:test) { bone :root, translation: [1, 2, 3], scale: [2, 3, 4] }
    rest = rig.joints[:root].last
    base = BattlefieldAnimation::Clip.new(:base, :test, rig, duration: 400) do
      track(:root) { keyframe 200, translation: [0, 2, 0] }
    end
    assert_equal [[[0, [1, 2, 3]], [200, [1, 4, 3]]], [[0, [0, 0, 0, 1]]], [[0, [2, 3, 4]]]],
                 base.channels(:root, rest)
    hit = BattlefieldAnimation::Clip.new(:hit, :test, rig, duration: 400, additive: true, layer: :impact) do
      track(:root) { keyframe 100, scale: [1.2, 1, 1] }
    end
    assert_equal [[[0, [0, 0, 0]]], [[0, [0, 0, 0, 1]]], [[0, [1, 1, 1]], [100, [1.2, 1, 1]]]],
                 hit.channels(:root, rest)
  end
end

# frozen_string_literal: true
require 'minitest/autorun'
require_relative 'battlefield_codegen'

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

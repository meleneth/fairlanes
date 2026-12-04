# frozen_string_literal: true
require 'minitest/autorun'
require 'tmpdir'
require_relative 'battlefield_atlas'

class BattlefieldAtlasTest < Minitest::Test
  def test_rgba_round_trip
    pixels = [255, 0, 0, 255, 0, 20, 255, 128].pack('C*')
    assert_equal [2, 1, pixels], BattlefieldAtlas.decode(BattlefieldAtlas.encode(2, 1, pixels))
  end

  def test_deterministic_layout_and_padding
    Dir.mktmpdir do |root|
      FileUtils.mkdir_p(File.join(root, 'monsters'))
      red = [255, 0, 0, 255].pack('C*')
      green = [0, 255, 0, 255].pack('C*')
      File.binwrite(File.join(root, 'monsters/z.png'), BattlefieldAtlas.encode(2, 3, green * 6))
      File.binwrite(File.join(root, 'monsters/a.png'), BattlefieldAtlas.encode(3, 2, red * 6))
      result = BattlefieldAtlas.compile(root)
      assert_equal result, BattlefieldAtlas.compile(root)
      width, height, pixels = BattlefieldAtlas.decode(result.first)
      assert_operator width, :<=, 4096
      assert_operator height, :<=, 4096
      assert_equal red, pixels.byteslice(0, 4)
      assert_includes result.last, 'monsters/a'
      assert_includes result.last, 'monsters/z'
      assert_operator result.last.index('monsters/a'), :<, result.last.index('monsters/z')
    end
  end

  def test_dilation_preserves_source_and_alpha
    clear = "\0".b * 4
    red = [190, 20, 40, 255].pack('C4')
    source = clear * 3 + red + clear * 3
    result = BattlefieldAtlas.dilate(7, 1, source)
    assert_equal clear * 3 + red + clear * 3, source
    assert_equal clear, result.byteslice(0, 4)
    assert_equal clear, result.byteslice(24, 4)
    assert_equal [190, 20, 40, 0].pack('C4'), result.byteslice(4, 4)
    assert_equal red, result.byteslice(12, 4)
    assert_equal [190, 20, 40, 0].pack('C4'), result.byteslice(20, 4)
  end

  def test_dilation_never_crosses_image_boundary
    red = [255, 0, 0, 255].pack('C4')
    clear = "\0".b * 4
    result = BattlefieldAtlas.dilate(4, 2, clear * 3 + red + clear * 4, radius: 1)
    assert_equal clear, result.byteslice(4 * 4, 4)
  end

  def test_rejects_bad_input
    assert_raises(ArgumentError) { BattlefieldAtlas.decode('not a png') }
    Dir.mktmpdir { |root| assert_raises(ArgumentError) { BattlefieldAtlas.compile(root) } }
  end
end

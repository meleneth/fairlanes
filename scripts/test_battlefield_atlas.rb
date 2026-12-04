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
      assert_includes pixels, red
      assert_includes pixels, green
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

  def test_mobile_effect_sources_have_cutout_alpha
    root = File.expand_path('../assets/mobile/textures/effects', __dir__)
    names = %w[
      aura beam bite blood_bloom burst cleanse field frost_crack glitch haste heal
      holy_nova impact observe poison_cloud projectile rocks_fall shield shock
      slash starfire sweep void_ripple
    ]
    assert_equal names, Dir.glob(File.join(root, '*.png')).map { |path| File.basename(path, '.png') }.sort
    names.each do |name|
      png = File.binread(File.join(root, "#{name}.png"))
      assert_equal [64, 64, 8, 6, 0, 0, 0], png.byteslice(16, 13).unpack('NNCCCCC'), name
      _, _, pixels = BattlefieldAtlas.decode(png)
      alpha = pixels.bytes.each_slice(4).map(&:last)
      assert_includes alpha, 0, name
      assert_operator alpha.max, :>, 40, name
    end
  end

  def test_packing_is_order_independent_and_nonoverlapping
    images = [['a', 28, 12, nil], ['b', 12, 28, nil],
              ['c', 12, 12, nil], ['d', 4, 12, nil]]
    w,h,entries = BattlefieldAtlas.layout(images)
    assert_equal [w,h,entries], BattlefieldAtlas.layout(images.reverse)
    pad = BattlefieldAtlas::PADDING
    entries.each do |_,x,y,ew,eh,_|
      assert_operator x-pad, :>=, 0
      assert_operator y-pad, :>=, 0
      assert_operator x+ew+pad, :<=, w
      assert_operator y+eh+pad, :<=, h
    end
    entries.combination(2) do |a,b|
      _,ax,ay,aw,ah = a
      _,bx,by,bw,bh = b
      assert ax+aw+2*pad <= bx || bx+bw+2*pad <= ax ||
             ay+ah+2*pad <= by || by+bh+2*pad <= ay
    end
  end

  def test_rejects_bad_input
    assert_raises(ArgumentError) { BattlefieldAtlas.decode('not a png') }
    Dir.mktmpdir { |root| assert_raises(ArgumentError) { BattlefieldAtlas.compile(root) } }
  end
end

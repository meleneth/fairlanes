# frozen_string_literal: true
require 'minitest/autorun'
require 'tmpdir'
require 'fileutils'
require_relative 'manyfold_sdk'
require 'manyfold/atlas'
require_relative 'battlefield_codegen'
require_relative 'battlefield_preview_assembly'
require_relative 'battlefield_uv_coverage'

class BattlefieldPreviewAssemblyTest < Minitest::Test
  ASSETS = File.expand_path('../assets/mobile', __dir__)

  def setup
    mesh_root = File.join(ASSETS, 'meshes')
    @mesh_reader = Manyfold::MeshCompiler.new(mesh_root)
    @uv_masks = {}
    @compiler = BattlefieldCompiler.new(mesh_root)
    Dir.glob(File.join(ASSETS, 'scenes', '*.rb')).sort.each do |path|
      @compiler.instance_eval(File.read(path), path)
    end
    @models = @compiler.preview_models
  end

  def test_wolf_assembly_preserves_named_parts_and_source_textures
    parts = @models.fetch('monster/grass_wolf')
    assert_equal 13, parts.size
    assert_equal parts.size, parts.map { |part| part[:id] }.uniq.size
    head = parts.find { |part| part[:id] == 'head' }
    assert_equal 'head', head.fetch(:mesh)
    assert_equal 'monsters/wolf/head', head.fetch(:texture)
    assert head.fetch(:explicit)
    assert_in_delta 0.61, head.fetch(:at)[1]
    assert_equal [0.36, 0.32, 0.39], head.fetch(:size)
    manifest = BattlefieldPreviewAssembly.manifest('monster/grass_wolf', parts, ASSETS)
    assert_equal 1, manifest.fetch(:schema)
    assert manifest.fetch(:tint)
    manifest.fetch(:parts).each do |part|
      assert File.file?(part.fetch(:obj))
      assert File.file?(part.fetch(:png))
    end
  end

  def test_grass_wolf_component_textures
    assert_component_textures('monster/grass_wolf', 'monsters/wolf', {
      'body' => %w[body],
      'head' => %w[head],
      'ear' => %w[ear_0 ear_1],
      'eye' => %w[eye_0 eye_1],
      'paw' => %w[paw_0_0 paw_0_1 paw_1_0 paw_1_1],
      'muzzle' => %w[muzzle],
      'nose' => %w[nose],
      'tail' => %w[tail],
    })
  end

  def test_moss_wolf_keeps_wolf_geometry_with_its_own_maps
    parts = @models.fetch('monster/moss_wolf')
    head = parts.find { |part| part[:id] == 'skin_head' }
    assert_equal 'monsters/moss_wolf/head', head.fetch(:texture)
    assert head.fetch(:explicit)
    base_head = @models.fetch('monster/grass_wolf').find { |part| part[:id] == 'head' }
    assert_equal base_head.values_at(:mesh, :at, :size), head.values_at(:mesh, :at, :size)
  end

  def test_mouse_component_maps_and_hero_explicit_map
    mouse = @models.fetch('monster/field_mouse').first
    assert_equal 'monsters/mouse/body', mouse.fetch(:texture)
    assert mouse.fetch(:explicit)
    @models.fetch('monster/field_mouse').each do |part|
      assert part.fetch(:explicit)
      assert File.file?(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png"))
    end
    sword = @models.fetch('hero/chibi').find { |part| part[:id] == 'sword' }
    assert_equal 'characters/parts/sword', sword.fetch(:texture)
    assert sword.fetch(:explicit)
  end

  def test_hare_component_maps
    parts = @models.fetch('monster/bumpkin_hare')
    assert_equal 10, parts.map { |part| part.fetch(:texture) }.uniq.size
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/hare/}, part.fetch(:texture)
      assert File.file?(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png"))
    end
  end

  def test_dust_hare_component_maps
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/dust_hare')
    assert_equal 17, parts.size
    assert_equal 10, parts.map { |part| part.fetch(:texture) }.uniq.size
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/dust_hare/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h))
    end
    assert @models.fetch('monster/bumpkin_hare').all? { |part| part.fetch(:texture).start_with?('monsters/hare/') }
  end

  def test_cat_component_maps
    parts = @models.fetch('monster/scaredy_cat')
    assert_equal 8, parts.map { |part| part.fetch(:texture) }.uniq.size
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/cat/}, part.fetch(:texture)
      assert File.file?(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png"))
    end
  end

  def test_badger_component_maps
    parts = @models.fetch('monster/honey_badger')
    assert_equal 10, parts.map { |part| part.fetch(:texture) }.uniq.size
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/badger/}, part.fetch(:texture)
      assert File.file?(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png"))
    end
  end

  def test_slime_component_maps
    parts = @models.fetch('monster/mire_squish')
    assert_equal 3, parts.map { |part| part.fetch(:texture) }.uniq.size
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/slime/}, part.fetch(:texture)
      assert File.file?(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png"))
    end
  end

  def test_barkling_component_maps
    parts = @models.fetch('monster/bark_smack')
    assert_equal 6, parts.map { |part| part.fetch(:texture) }.uniq.size
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/barkling/}, part.fetch(:texture)
      assert File.file?(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png"))
    end
  end

  def test_toad_component_maps
    parts = @models.fetch('monster/poison_toad')
    assert_equal 5, parts.map { |part| part.fetch(:texture) }.uniq.size
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/toad/}, part.fetch(:texture)
      assert File.file?(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png"))
    end
  end

  def test_squirrel_component_maps_and_plume
    parts = @models.fetch('monster/squirrel_brigand')
    assert_equal 8, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 4, parts.count { |part| part.fetch(:id).start_with?('tail_') }
    refute parts.any? { |part| part.fetch(:id).start_with?('inner_ear_') }
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/squirrel/}, part.fetch(:texture)
      assert File.file?(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png"))
    end
  end

  def test_spider_component_maps
    parts = @models.fetch('monster/webling_spider')
    assert_equal 7, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 8, parts.count { |part| part.fetch(:id).end_with?('_upper') }
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/spider/}, part.fetch(:texture)
      assert File.file?(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png"))
    end
  end

  def test_boar_component_maps_and_uv_coverage
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/bristle_boar')
    assert_equal 19, parts.size
    assert_equal 10, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 2, parts.count { |part| part.fetch(:id).start_with?('tusk_') }
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/boar/}, part.fetch(:texture)
      path = File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")
      w, h, pixels = Manyfold::Atlas.decode(File.binread(path))
      mask = BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h)
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, mask)
    end
    %w[snowdrift_bison shield_bison].each do |name|
      refute @models.fetch("monster/#{name}").any? { |part| part.fetch(:texture).start_with?('monsters/boar/') }
    end
  end

  def test_meerkat_component_maps_and_upright_silhouette
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/prairie_meerkat')
    assert_equal 17, parts.size
    assert_equal 10, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 2, parts.count { |part| part.fetch(:id).start_with?('eye_patch_') }
    body = parts.find { |part| part.fetch(:id) == 'body' }
    assert_operator body.fetch(:size)[1], :>, body.fetch(:size)[2]
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/meerkat/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      mask = BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h)
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, mask)
    end
  end

  def test_mosquito_component_maps
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/mosquito_choir')
    assert_equal 7, parts.size
    assert_equal 6, parts.map { |part| part.fetch(:texture) }.uniq.size
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/mosquito/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h))
    end
    refute @models.fetch('monster/carrion_dragonfly').any? { |part| part.fetch(:texture).start_with?('monsters/mosquito/') }
  end

  def test_dragonfly_component_maps_and_four_wings
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/dragonfly_cutter')
    assert_equal 20, parts.size
    assert_equal 8, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 4, parts.count { |part| part.fetch(:id).match?(/\A(?:forewing|hindwing)_/) }
    assert_equal 6, parts.count { |part| part.fetch(:id).start_with?('leg_') }
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/dragonfly/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h))
    end
    refute @models.fetch('monster/carrion_dragonfly').any? { |part| part.fetch(:texture).start_with?('monsters/dragonfly/') }
  end

  def test_bog_snail_component_maps_and_uv_coverage
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/bog_snail')
    assert_equal 8, parts.size
    assert_equal 6, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 2, parts.count { |part| part.fetch(:id).start_with?('stalk_') }
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/snail/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h))
    end
    refute @models.fetch('monster/snail_lantern').any? { |part| part.fetch(:texture).start_with?('monsters/snail/') }
  end

  def test_cave_bat_component_maps
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/cave_bat')
    assert_equal 13, parts.size
    assert_equal 9, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 2, parts.count { |part| part.fetch(:id).start_with?('fang_') }
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/bat/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h))
    end
    refute @models.fetch('monster/echo_moth').any? { |part| part.fetch(:texture).start_with?('monsters/bat/') }
  end

  def test_blind_scorpion_component_maps
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/blind_scorpion')
    assert_equal 37, parts.size
    assert_equal 11, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 8, parts.count { |part| part.fetch(:id).end_with?('_upper') }
    assert_equal 4, parts.count { |part| part.fetch(:id).start_with?('tail_segment_') }
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/blind_scorpion/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h))
    end
    refute @models.fetch('monster/sand_scorpion').any? { |part| part.fetch(:texture).start_with?('monsters/blind_scorpion/') }
  end

  def test_echo_moth_component_maps
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/echo_moth')
    assert_equal 12, parts.size
    assert_equal 9, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 2, parts.count { |part| part.fetch(:id).start_with?('hindwing_') }
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/moth/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h))
    end
    refute @models.fetch('monster/cave_bat').any? { |part| part.fetch(:texture).start_with?('monsters/moth/') }
  end

  def test_sand_scorpion_component_maps
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/sand_scorpion')
    assert_equal 37, parts.size
    assert_equal 11, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 8, parts.count { |part| part.fetch(:id).end_with?('_upper') }
    assert_equal 4, parts.count { |part| part.fetch(:id).start_with?('tail_segment_') }
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/sand_scorpion/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h))
    end
    %w[blind_scorpion glass_scorpion].each do |name|
      refute @models.fetch("monster/#{name}").any? { |part| part.fetch(:texture).start_with?('monsters/sand_scorpion/') }
    end
  end

  def test_tarantula_nomad_component_maps
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/tarantula_nomad')
    assert_equal 30, parts.size
    assert_equal 7, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 8, parts.count { |part| part.fetch(:id).end_with?('_upper') }
    assert_equal 2, parts.count { |part| part.fetch(:id).start_with?('fang_') }
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/tarantula/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h))
    end
    refute @models.fetch('monster/webling_spider').any? { |part| part.fetch(:texture).start_with?('monsters/tarantula/') }
  end

  def test_briar_hexling_component_maps
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/briar_hexling')
    assert_equal 9, parts.size
    assert_equal 6, parts.map { |part| part.fetch(:texture) }.uniq.size
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/briar_hexling/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h))
    end
    assert @models.fetch('monster/bark_smack').all? { |part| part.fetch(:texture).start_with?('monsters/barkling/') }
  end

  def test_owlshade_component_maps
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/owlshade')
    assert_equal 14, parts.size
    assert_equal 10, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 2, parts.count { |part| part.fetch(:id).start_with?('disc_') }
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/owlshade/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h))
    end
    refute @models.fetch('monster/smoke_crow').any? { |part| part.fetch(:texture).start_with?('monsters/owlshade/') }
  end

  def test_lantern_snail_component_maps
    require_relative 'manyfold_sdk'
require 'manyfold/atlas'
    require_relative 'battlefield_uv_coverage'
    parts = @models.fetch('monster/snail_lantern')
    assert_equal 9, parts.size
    assert_equal 7, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 'monsters/lantern_snail/lantern', parts.find { |part| part.fetch(:id) == 'lantern' }.fetch(:texture)
    reader = Manyfold::MeshCompiler.new(File.join(ASSETS, 'meshes'))
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/lantern_snail/}, part.fetch(:texture)
      w, h, pixels = Manyfold::Atlas.decode(File.binread(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png")))
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, BattlefieldUvCoverage.mask(reader.read(part.fetch(:mesh)), w, h))
    end
    assert @models.fetch('monster/bog_snail').all? { |part| part.fetch(:texture).start_with?('monsters/snail/') }
  end

  def test_stag_component_maps
    parts = @models.fetch('monster/antler_stag')
    assert_equal 10, parts.map { |part| part.fetch(:texture) }.uniq.size
    assert_equal 6, parts.count { |part| part.fetch(:id).start_with?('antler_') }
    parts.each do |part|
      assert part.fetch(:explicit)
      assert_match %r{\Amonsters/stag/}, part.fetch(:texture)
      assert File.file?(File.join(ASSETS, 'textures', "#{part.fetch(:texture)}.png"))
    end
  end

  def test_woodland_animal_silhouettes_have_distinct_named_parts
    mouse = @models.fetch('monster/field_mouse').map { |part| part.fetch(:id) }
    hare = @models.fetch('monster/bumpkin_hare').map { |part| part.fetch(:id) }
    cat = @models.fetch('monster/scaredy_cat').map { |part| part.fetch(:id) }
    badger = @models.fetch('monster/honey_badger').map { |part| part.fetch(:id) }
    assert_includes mouse, 'tail_3'
    assert_includes hare, 'haunch_0'
    assert_includes hare, 'haunch_1'
    assert_includes hare, 'inner_ear_0'
    assert_includes hare, 'inner_ear_1'
    assert_includes cat, 'tail_3'
    assert_includes badger, 'mantle'
    assert_includes badger, 'crown'
    [mouse, hare, cat, badger].each do |ids|
      assert_equal ids.size, ids.uniq.size
    end
  end

  def test_choir_wisp_component_textures
    assert_component_textures('monster/choir_wisp', 'monsters/choir_wisp', {
      'core' => %w[core],
      'crown' => %w[crown],
      'satellite' => %w[satellite_0 satellite_1],
      'eye' => %w[eye_0 eye_1],
      'trail' => %w[trail],
    })
  end

  def test_ice_mote_component_textures
    assert_component_textures('monster/ice_mote', 'monsters/ice_mote', {
      'core' => %w[core],
      'crown' => %w[crown],
      'satellite' => %w[satellite_0 satellite_1],
      'eye' => %w[eye_0 eye_1],
      'trail' => %w[trail],
    })
  end

  def test_blue_screen_wisp_component_textures
    assert_component_textures('monster/blue_screen_wisp', 'monsters/blue_screen_wisp', {
      'core' => %w[skin_core],
      'crown' => %w[skin_crown],
      'satellite' => %w[skin_satellite_0 skin_satellite_1],
      'eye' => %w[skin_eye_0 skin_eye_1],
      'trail' => %w[skin_trail],
    })
  end

  def test_null_mote_component_textures
    assert_component_textures('monster/null_mote', 'monsters/null_mote', {
      'core' => %w[core],
      'crown' => %w[crown],
      'satellite' => %w[satellite_0 satellite_1],
      'eye' => %w[eye_0 eye_1],
      'trail' => %w[trail],
    })
  end

  def test_miasma_toad_component_textures
    assert_component_textures('monster/miasma_toad', 'monsters/miasma_toad', {
      'body' => %w[skin_body],
      'head' => %w[skin_head],
      'haunch' => %w[skin_haunch_0 skin_haunch_1],
      'eye_stalk' => %w[skin_eye_stalk_0 skin_eye_stalk_1],
      'eye' => %w[skin_eye_0 skin_eye_1],
    })
  end

  def test_gorecap_sprout_component_textures
    assert_component_textures('monster/gorecap_sprout', 'monsters/gorecap_sprout', {
      'stalk' => %w[stalk],
      'cap' => %w[cap],
      'arm' => %w[arm_0 arm_1],
      'foot' => %w[foot_0 foot_1],
      'eye' => %w[eye_0 eye_1],
      'cap_spot' => %w[cap_spot_0 cap_spot_1],
    })
  end

  def test_rotcap_elder_component_textures
    assert_component_textures('monster/rotcap_elder', 'monsters/rotcap_elder', {
      'stalk' => %w[stalk],
      'cap' => %w[cap],
      'arm' => %w[arm_0 arm_1],
      'foot' => %w[foot_0 foot_1],
      'eye' => %w[eye_0 eye_1],
      'cap_spot' => %w[cap_spot_0 cap_spot_1],
      'spore_crown' => %w[spore_crown],
    })
  end

  def test_carrion_dragonfly_component_textures
    assert_component_textures('monster/carrion_dragonfly', 'monsters/carrion_dragonfly', {
      'thorax' => %w[thorax],
      'head' => %w[head],
      'abdomen' => %w[abdomen_0 abdomen_1 abdomen_2 abdomen_3],
      'wing_0' => %w[forewing_0 hindwing_0],
      'eye' => %w[eye_0 eye_1],
      'mandible' => %w[mandible_0 mandible_1],
      'leg' => %w[leg_0_0 leg_0_1 leg_0_2 leg_1_0 leg_1_1 leg_1_2],
      'wing_1' => %w[forewing_1 hindwing_1],
    })
  end

  def test_sludge_saint_component_textures
    assert_component_textures('monster/sludge_saint', 'monsters/sludge_saint', {
      'body' => %w[skin_body],
      'crown' => %w[skin_crown],
      'eye' => %w[skin_eye_0 skin_eye_1],
      'arm' => %w[arm_0 arm_1],
      'frond' => %w[frond_0 frond_1 frond_2 frond_3 frond_4],
    })
  end

  def test_yeti_component_textures
    assert_component_textures('monster/yeti', 'monsters/yeti', {
      'body' => %w[body],
      'head' => %w[head],
      'arm' => %w[arm_0 arm_1],
      'fist' => %w[fist_0 fist_1],
      'foot' => %w[foot_0 foot_1],
      'eye' => %w[eye_0 eye_1],
      'horn' => %w[horn_0 horn_1],
      'chest_core' => %w[chest_core],
    })
  end

  def test_orbital_yeti_component_textures
    assert_component_textures('monster/orbital_yeti', 'monsters/orbital_yeti', {
      'body' => %w[body],
      'head' => %w[head],
      'arm' => %w[arm_0 arm_1],
      'fist' => %w[fist_0 fist_1],
      'foot' => %w[foot_0 foot_1],
      'eye' => %w[eye_0 eye_1],
      'horn' => %w[horn_0 horn_1],
      'chest_core' => %w[chest_core],
      'helmet' => %w[helmet],
      'visor' => %w[visor],
    })
  end

  def test_stormtick_imp_component_textures
    assert_component_textures('monster/stormtick_imp', 'monsters/stormtick_imp', {
      'body' => %w[body],
      'head' => %w[head],
      'arm' => %w[arm_0 arm_1],
      'fist' => %w[fist_0 fist_1],
      'foot' => %w[foot_0 foot_1],
      'eye' => %w[eye_0 eye_1],
      'horn' => %w[horn_0 horn_1],
      'chest_core' => %w[chest_core],
    })
  end

  def test_fork_bomb_imp_component_textures
    assert_component_textures('monster/fork_bomb_imp', 'monsters/fork_bomb_imp', {
      'body' => %w[body],
      'head' => %w[head],
      'arm' => %w[arm_0 arm_1],
      'fist' => %w[fist_0 fist_1],
      'foot' => %w[foot_0 foot_1],
      'eye' => %w[eye_0 eye_1],
      'horn' => %w[horn_0 horn_1],
      'chest_core' => %w[chest_core],
    })
  end

  def test_pickaxe_goblin_component_textures
    assert_component_textures('monster/pickaxe_goblin', 'monsters/pickaxe_goblin', {
      'body' => %w[body],
      'head' => %w[head],
      'arm' => %w[arm_0 arm_1],
      'fist' => %w[fist_0 fist_1],
      'foot' => %w[foot_0 foot_1],
      'eye' => %w[eye_0 eye_1],
      'horn' => %w[horn_0 horn_1],
      'chest_core' => %w[chest_core],
      'helmet' => %w[helmet],
      'pick_handle' => %w[pick_handle],
      'pick_head' => %w[pick_head],
    })
  end

  def test_visitor_herald_component_textures
    assert_component_textures('monster/visitor_herald', 'monsters/visitor_herald', {
      'body' => %w[body],
      'head' => %w[head],
      'arm' => %w[arm_0 arm_1],
      'fist' => %w[fist_0 fist_1],
      'foot' => %w[foot_0 foot_1],
      'eye' => %w[eye_0 eye_1],
      'horn' => %w[horn_0 horn_1],
      'chest_core' => %w[chest_core],
      'mantle' => %w[mantle],
    })
  end

  def test_rimefang_hare_component_textures
    assert_component_textures('monster/rimefang_hare', 'monsters/rimefang_hare', {
      'body' => %w[skin_body],
      'head' => %w[skin_head],
      'ear' => %w[skin_ear_0 skin_ear_1],
      'eye' => %w[skin_eye_0 skin_eye_1],
      'paw' => %w[skin_paw_0_0 skin_paw_0_1 skin_paw_1_0 skin_paw_1_1],
      'muzzle' => %w[skin_muzzle],
      'nose' => %w[skin_nose],
      'tail' => %w[skin_tail],
      'haunch' => %w[skin_haunch_0 skin_haunch_1],
      'inner_ear' => %w[skin_inner_ear_0 skin_inner_ear_1],
      'fang' => %w[fang_0 fang_1],
    })
  end

  def test_moss_wolf_component_textures
    assert_component_textures('monster/moss_wolf', 'monsters/moss_wolf', {
      'body' => %w[skin_body],
      'head' => %w[skin_head],
      'ear' => %w[skin_ear_0 skin_ear_1],
      'eye' => %w[skin_eye_0 skin_eye_1],
      'paw' => %w[skin_paw_0_0 skin_paw_0_1 skin_paw_1_0 skin_paw_1_1],
      'muzzle' => %w[skin_muzzle],
      'nose' => %w[skin_nose],
      'tail' => %w[skin_tail],
    })
  end

  def test_powder_rat_component_textures
    assert_component_textures('monster/powder_rat', 'monsters/powder_rat', {
      'body' => %w[skin_body],
      'head' => %w[skin_head],
      'ear' => %w[skin_ear_0 skin_ear_1],
      'eye' => %w[skin_eye_0 skin_eye_1],
      'paw' => %w[skin_paw_0_0 skin_paw_0_1 skin_paw_1_0 skin_paw_1_1],
      'muzzle' => %w[skin_muzzle],
      'nose' => %w[skin_nose],
      'tail' => %w[skin_tail_0 skin_tail_1 skin_tail_2 skin_tail_3],
    })
  end

  def test_rifle_hare_component_textures
    assert_component_textures('monster/rifle_hare', 'monsters/rifle_hare', {
      'body' => %w[skin_body],
      'head' => %w[skin_head],
      'ear' => %w[skin_ear_0 skin_ear_1],
      'eye' => %w[skin_eye_0 skin_eye_1],
      'paw' => %w[skin_paw_0_0 skin_paw_0_1 skin_paw_1_0 skin_paw_1_1],
      'muzzle' => %w[skin_muzzle],
      'nose' => %w[skin_nose],
      'tail' => %w[skin_tail],
      'haunch' => %w[skin_haunch_0 skin_haunch_1],
      'inner_ear' => %w[skin_inner_ear_0 skin_inner_ear_1],
      'rifle_stock' => %w[rifle_stock],
      'rifle_receiver' => %w[rifle_receiver],
      'rifle_barrel' => %w[rifle_barrel],
    })
  end

  def test_trench_wolf_component_textures
    assert_component_textures('monster/trench_wolf', 'monsters/trench_wolf', {
      'body' => %w[skin_body],
      'head' => %w[skin_head],
      'ear' => %w[skin_ear_0 skin_ear_1],
      'eye' => %w[skin_eye_0 skin_eye_1],
      'paw' => %w[skin_paw_0_0 skin_paw_0_1 skin_paw_1_0 skin_paw_1_1],
      'muzzle' => %w[skin_muzzle],
      'nose' => %w[skin_nose],
      'tail' => %w[skin_tail],
      'collar' => %w[collar],
    })
  end

  def test_grenadier_badger_component_textures
    assert_component_textures('monster/grenadier_badger', 'monsters/grenadier_badger', {
      'body' => %w[skin_body],
      'head' => %w[skin_head],
      'ear' => %w[skin_ear_0 skin_ear_1],
      'eye' => %w[skin_eye_0 skin_eye_1],
      'paw' => %w[skin_paw_0_0 skin_paw_0_1 skin_paw_1_0 skin_paw_1_1],
      'muzzle' => %w[skin_muzzle],
      'nose' => %w[skin_nose],
      'tail' => %w[skin_tail],
      'mantle' => %w[skin_mantle],
      'crown' => %w[skin_crown],
      'satchel' => %w[satchel],
    })
  end

  def test_holo_tarantula_component_textures
    assert_component_textures('monster/holo_tarantula', 'monsters/holo_tarantula', {
      'abdomen' => %w[skin_abdomen],
      'cephalothorax' => %w[skin_cephalothorax],
      'upper' => %w[
        skin_leg_0_0_upper skin_leg_0_1_upper skin_leg_0_2_upper skin_leg_0_3_upper
        skin_leg_1_0_upper skin_leg_1_1_upper skin_leg_1_2_upper skin_leg_1_3_upper
      ],
      'joint' => %w[
        skin_leg_0_0_joint skin_leg_0_1_joint skin_leg_0_2_joint skin_leg_0_3_joint
        skin_leg_1_0_joint skin_leg_1_1_joint skin_leg_1_2_joint skin_leg_1_3_joint
      ],
      'lower' => %w[
        skin_leg_0_0_lower skin_leg_0_1_lower skin_leg_0_2_lower skin_leg_0_3_lower
        skin_leg_1_0_lower skin_leg_1_1_lower skin_leg_1_2_lower skin_leg_1_3_lower
      ],
      'eye' => %w[skin_eye_0 skin_eye_1],
      'fang' => %w[skin_fang_0 skin_fang_1],
    })
  end

  def test_cache_bat_component_textures
    assert_component_textures('monster/cache_bat', 'monsters/cache_bat', {
      'body' => %w[skin_body],
      'head' => %w[skin_head],
      'wing_0' => %w[skin_wing_0],
      'ear' => %w[skin_horn_0 skin_horn_1],
      'eye' => %w[skin_eye_0 skin_eye_1],
      'foot' => %w[skin_foot_0 skin_foot_1],
      'wing_1' => %w[skin_wing_1],
      'muzzle' => %w[skin_muzzle],
      'fang' => %w[skin_fang_0 skin_fang_1],
    })
  end

  def test_snowdrift_bison_component_textures
    assert_component_textures('monster/snowdrift_bison', 'monsters/snowdrift_bison', {
      'body' => %w[body],
      'head' => %w[head],
      'muzzle' => %w[muzzle],
      'nose' => %w[nose],
      'tail' => %w[tail],
      'ear' => %w[ear_0 ear_1],
      'eye' => %w[eye_0 eye_1],
      'leg' => %w[leg_0_0 leg_0_1 leg_1_0 leg_1_1],
      'hoof' => %w[hoof_0_0 hoof_0_1 hoof_1_0 hoof_1_1],
      'horn' => %w[horn_0 horn_1],
      'hump' => %w[hump],
    })
  end

  def test_shield_bison_component_textures
    assert_component_textures('monster/shield_bison', 'monsters/shield_bison', {
      'body' => %w[body],
      'head' => %w[head],
      'muzzle' => %w[muzzle],
      'nose' => %w[nose],
      'tail' => %w[tail],
      'ear' => %w[ear_0 ear_1],
      'eye' => %w[eye_0 eye_1],
      'leg' => %w[leg_0_0 leg_0_1 leg_1_0 leg_1_1],
      'hoof' => %w[hoof_0_0 hoof_0_1 hoof_1_0 hoof_1_1],
      'horn' => %w[horn_0 horn_1],
      'hump' => %w[hump],
      'brow_plate' => %w[brow_plate],
      'back_plate' => %w[back_plate],
    })
  end

  def test_berg_wyrm_component_textures
    assert_component_textures('monster/berg_wyrm', 'monsters/berg_wyrm', {
      'segment' => %w[segment_0 segment_1 segment_2 segment_3 segment_4 segment_5 segment_6],
      'head' => %w[head],
      'eye' => %w[eye_0 eye_1],
      'fin_0' => %w[fin_0],
      'fin_1' => %w[fin_1],
      'snout' => %w[snout],
    })
  end

  def test_packet_snake_component_textures
    assert_component_textures('monster/packet_snake', 'monsters/packet_snake', {
      'segment' => %w[segment_0 segment_1 segment_2 segment_3 segment_4 segment_5 segment_6],
      'head' => %w[head],
      'eye' => %w[eye_0 eye_1],
      'fin_0' => %w[fin_0],
      'fin_1' => %w[fin_1],
      'snout' => %w[snout],
    })
  end

  def test_bilge_eel_component_textures
    assert_component_textures('monster/bilge_eel', 'monsters/bilge_eel', {
      'segment' => %w[segment_0 segment_1 segment_2 segment_3 segment_4 segment_5 segment_6],
      'head' => %w[head],
      'eye' => %w[eye_0 eye_1],
      'fin_0' => %w[fin_0],
      'fin_1' => %w[fin_1],
      'snout' => %w[snout],
    })
  end

  def test_swordfish_duelist_component_textures
    assert_component_textures('monster/swordfish_duelist', 'monsters/swordfish_duelist', {
      'segment' => %w[segment_0 segment_1 segment_2 segment_3 segment_4 segment_5 segment_6],
      'head' => %w[head],
      'eye' => %w[eye_0 eye_1],
      'fin_0' => %w[fin_0],
      'fin_1' => %w[fin_1],
      'snout' => %w[snout],
      'dorsal' => %w[dorsal],
      'tail_0' => %w[tail_0],
      'tail_1' => %w[tail_1],
    })
  end

  def test_narwhal_gunner_component_textures
    assert_component_textures('monster/narwhal_gunner', 'monsters/narwhal_gunner', {
      'segment' => %w[segment_0 segment_1 segment_2 segment_3 segment_4 segment_5 segment_6],
      'head' => %w[head],
      'eye' => %w[eye_0 eye_1],
      'fin_0' => %w[fin_0],
      'fin_1' => %w[fin_1],
      'snout' => %w[snout],
      'scope' => %w[scope],
    })
  end

  def test_deck_kraken_component_textures
    assert_component_textures('monster/deck_kraken', 'monsters/deck_kraken', {
      'mantle' => %w[mantle],
      'tentacle' => %w[
        tentacle_0_0 tentacle_0_1 tentacle_0_2 tentacle_1_0
        tentacle_1_1 tentacle_1_2 tentacle_2_0 tentacle_2_1
        tentacle_2_2 tentacle_3_0 tentacle_3_1 tentacle_3_2
        tentacle_4_0 tentacle_4_1 tentacle_4_2 tentacle_5_0
        tentacle_5_1 tentacle_5_2 tentacle_6_0 tentacle_6_1
        tentacle_6_2 tentacle_7_0 tentacle_7_1 tentacle_7_2
      ],
      'eye' => %w[eye_0 eye_1],
    })
  end

  def test_null_kraken_component_textures
    assert_component_textures('monster/null_kraken', 'monsters/null_kraken', {
      'mantle' => %w[mantle],
      'tentacle' => %w[
        tentacle_0_0 tentacle_0_1 tentacle_0_2 tentacle_1_0
        tentacle_1_1 tentacle_1_2 tentacle_2_0 tentacle_2_1
        tentacle_2_2 tentacle_3_0 tentacle_3_1 tentacle_3_2
        tentacle_4_0 tentacle_4_1 tentacle_4_2 tentacle_5_0
        tentacle_5_1 tentacle_5_2 tentacle_6_0 tentacle_6_1
        tentacle_6_2 tentacle_7_0 tentacle_7_1 tentacle_7_2
      ],
      'eye' => %w[eye_0 eye_1],
    })
  end

  def test_salamander_component_textures
    assert_component_textures('monster/salamander', 'monsters/salamander', {
      'body' => %w[body],
      'head' => %w[head],
      'muzzle' => %w[muzzle],
      'eye' => %w[eye_0 eye_1],
      'leg' => %w[leg_0_0 leg_0_1 leg_1_0 leg_1_1],
      'foot' => %w[foot_0_0 foot_0_1 foot_1_0 foot_1_1],
      'tail' => %w[tail_0 tail_1 tail_2 tail_3],
    })
  end

  def test_fire_drake_component_textures
    assert_component_textures('monster/fire_drake', 'monsters/fire_drake', {
      'body' => %w[body],
      'head' => %w[head],
      'wing_0' => %w[wing_0],
      'horn' => %w[horn_0 horn_1],
      'eye' => %w[eye_0 eye_1],
      'foot' => %w[foot_0 foot_1],
      'wing_1' => %w[wing_1],
      'crest' => %w[crest],
      'muzzle' => %w[muzzle],
      'tail' => %w[tail_0 tail_1 tail_2],
    })
  end

  def test_glass_lizard_component_textures
    assert_component_textures('monster/glass_lizard', 'monsters/glass_lizard', {
      'body' => %w[body],
      'head' => %w[head],
      'muzzle' => %w[muzzle],
      'eye' => %w[eye_0 eye_1],
      'leg' => %w[leg_0_0 leg_0_1 leg_1_0 leg_1_1],
      'foot' => %w[foot_0_0 foot_0_1 foot_1_0 foot_1_1],
      'tail' => %w[tail_0 tail_1 tail_2 tail_3],
      'crest' => %w[crest_0 crest_1 crest_2 crest_3],
    })
  end

  def test_prism_newt_component_textures
    assert_component_textures('monster/prism_newt', 'monsters/prism_newt', {
      'body' => %w[body],
      'head' => %w[head],
      'muzzle' => %w[muzzle],
      'eye' => %w[eye_0 eye_1],
      'leg' => %w[leg_0_0 leg_0_1 leg_1_0 leg_1_1],
      'foot' => %w[foot_0_0 foot_0_1 foot_1_0 foot_1_1],
      'tail' => %w[tail_0 tail_1 tail_2 tail_3],
      'crest' => %w[crest_0 crest_1 crest_2 crest_3],
    })
  end

  def test_chrome_gecko_component_textures
    assert_component_textures('monster/chrome_gecko', 'monsters/chrome_gecko', {
      'body' => %w[body],
      'head' => %w[head],
      'muzzle' => %w[muzzle],
      'eye' => %w[eye_0 eye_1],
      'leg' => %w[leg_0_0 leg_0_1 leg_1_0 leg_1_1],
      'foot' => %w[foot_0_0 foot_0_1 foot_1_0 foot_1_1],
      'tail' => %w[tail_0 tail_1 tail_2 tail_3],
      'crest' => %w[crest_0 crest_1 crest_2 crest_3],
    })
  end

  def test_ceiling_grudge_component_textures
    assert_component_textures('monster/ceiling_grudge', 'monsters/ceiling_grudge', {
      'torso' => %w[torso],
      'head' => %w[head],
      'core' => %w[core],
      'shoulder' => %w[shoulder_0 shoulder_1],
      'arm' => %w[arm_0 arm_1],
      'fist' => %w[fist_0 fist_1],
      'leg' => %w[leg_0 leg_1],
      'eye' => %w[eye_0 eye_1],
    })
  end

  def test_rust_loader_component_textures
    assert_component_textures('monster/rust_loader', 'monsters/rust_loader', {
      'torso' => %w[torso],
      'head' => %w[head],
      'core' => %w[core],
      'shoulder' => %w[shoulder_0 shoulder_1],
      'arm' => %w[arm_0 arm_1],
      'fist' => %w[fist_0 fist_1],
      'leg' => %w[leg_0 leg_1],
      'eye' => %w[eye_0 eye_1],
      'joint' => %w[joint_0 joint_1],
    })
  end

  def test_kernel_grudge_component_textures
    assert_component_textures('monster/kernel_grudge', 'monsters/kernel_grudge', {
      'torso' => %w[torso],
      'head' => %w[head],
      'core' => %w[core],
      'shoulder' => %w[shoulder_0 shoulder_1],
      'arm' => %w[arm_0 arm_1],
      'fist' => %w[fist_0 fist_1],
      'leg' => %w[leg_0 leg_1],
      'eye' => %w[eye_0 eye_1],
      'joint' => %w[joint_0 joint_1],
    })
  end

  def test_segfault_loader_component_textures
    assert_component_textures('monster/segfault_loader', 'monsters/segfault_loader', {
      'torso' => %w[torso],
      'head' => %w[head],
      'core' => %w[core],
      'shoulder' => %w[shoulder_0 shoulder_1],
      'arm' => %w[arm_0 arm_1],
      'fist' => %w[fist_0 fist_1],
      'leg' => %w[leg_0 leg_1],
      'eye' => %w[eye_0 eye_1],
      'joint' => %w[joint_0 joint_1],
    })
  end

  def test_mine_canary_revenant_component_textures
    assert_component_textures('monster/mine_canary_revenant', 'monsters/mine_canary_revenant', {
      'body' => %w[body],
      'head' => %w[head],
      'wing_0' => %w[wing_0],
      'eye' => %w[eye_0 eye_1],
      'wing_1' => %w[wing_1],
      'beak' => %w[beak],
      'tail' => %w[tail],
      'talon' => %w[talon_0 talon_1],
    })
  end

  def test_smoke_crow_component_textures
    assert_component_textures('monster/smoke_crow', 'monsters/smoke_crow', {
      'body' => %w[body],
      'head' => %w[head],
      'wing_0' => %w[wing_0],
      'eye' => %w[eye_0 eye_1],
      'wing_1' => %w[wing_1],
      'beak' => %w[beak],
      'tail' => %w[tail],
      'talon' => %w[talon_0 talon_1],
    })
  end

  def test_glass_scorpion_component_textures
    assert_component_textures('monster/glass_scorpion', 'monsters/glass_scorpion', {
      'abdomen' => %w[abdomen],
      'cephalothorax' => %w[cephalothorax],
      'upper' => %w[
        leg_0_0_upper leg_0_1_upper leg_0_2_upper leg_0_3_upper
        leg_1_0_upper leg_1_1_upper leg_1_2_upper leg_1_3_upper
      ],
      'joint' => %w[
        leg_0_0_joint leg_0_1_joint leg_0_2_joint leg_0_3_joint
        leg_1_0_joint leg_1_1_joint leg_1_2_joint leg_1_3_joint
      ],
      'lower' => %w[
        leg_0_0_lower leg_0_1_lower leg_0_2_lower leg_0_3_lower
        leg_1_0_lower leg_1_1_lower leg_1_2_lower leg_1_3_lower
      ],
      'eye' => %w[eye_0 eye_1],
      'claw_arm' => %w[claw_arm_0 claw_arm_1],
      'pincer_0' => %w[pincer_0],
      'pincer_1' => %w[pincer_1],
      'tail' => %w[tail_segment_0 tail_segment_1 tail_segment_2 tail_segment_3],
      'stinger' => %w[stinger],
    })
  end

  def test_neon_orchid_component_textures
    assert_component_textures('monster/neon_orchid', 'monsters/neon_orchid', {
      'stem' => %w[stem],
      'petal' => %w[petal_0 petal_1 petal_2 petal_3 petal_4 petal_5],
      'root' => %w[root_0 root_1],
      'core' => %w[core],
    })
  end

  def test_starfire_anomaly_component_textures
    assert_component_textures('monster/starfire_anomaly', 'monsters/starfire_anomaly', {
      'core' => %w[core],
      'ember' => %w[satellite_0 satellite_2 satellite_4 satellite_6 satellite_8 satellite_10],
      'ion' => %w[satellite_1 satellite_3 satellite_5 satellite_7 satellite_9 satellite_11],
    })
  end

  def test_drill_beetle_component_textures
    assert_component_textures('monster/drill_beetle', 'monsters/drill_beetle', {
      'body' => %w[body],
      'head' => %w[head],
      'seam' => %w[seam],
      'shell' => %w[shell_0 shell_1],
      'eye' => %w[eye_0 eye_1],
      'leg' => %w[leg_0_0 leg_0_1 leg_0_2 leg_1_0 leg_1_1 leg_1_2],
      'foot' => %w[foot_0_0 foot_0_1 foot_0_2 foot_1_0 foot_1_1 foot_1_2],
      'drill' => %w[drill],
    })
  end

  def test_scarecrow_component_textures
    assert_component_textures('model/scarecrow', 'monsters/scarecrow', {
      'post' => %w[post],
      'crossbar' => %w[crossbar],
      'shirt' => %w[shirt],
      'head' => %w[head],
      'hat' => %w[hat],
      'target' => %w[target],
      'bullseye' => %w[bullseye],
    })
  end

  def test_registered_bestiary_uses_dedicated_uv_masked_component_textures
    content_library = File.expand_path('../ruby/fairlanes_content/lib', __dir__)
    $LOAD_PATH.unshift(content_library) unless $LOAD_PATH.include?(content_library)
    require 'fairlanes_content/declaration_set'
    declarations = FairlanesContent::DeclarationSet.load_file(
      File.join(__dir__, 'fairlanes_content_declarations.rb')
    )
    bestiary = @models.select { |name, _| name.start_with?('monster/') }
    assert_equal declarations.monsters.map { |monster| "monster/#{monster.id}" }.sort, bestiary.keys.sort

    # Preserve the original directories of the earliest dedicated kits.
    texture_sets = {
      antler_stag: 'stag', bark_smack: 'barkling', bog_snail: 'snail',
      bristle_boar: 'boar', bumpkin_hare: 'hare', cave_bat: 'bat',
      dragonfly_cutter: 'dragonfly', echo_moth: 'moth', field_mouse: 'mouse',
      grass_wolf: 'wolf', honey_badger: 'badger', mire_squish: 'slime',
      mosquito_choir: 'mosquito', poison_toad: 'toad', prairie_meerkat: 'meerkat',
      scaredy_cat: 'cat', snail_lantern: 'lantern_snail', squirrel_brigand: 'squirrel',
      tarantula_nomad: 'tarantula', webling_spider: 'spider'
    }
    bestiary.each do |name, parts|
      id = name.delete_prefix('monster/')
      prefix = "monsters/#{texture_sets.fetch(id.to_sym, id)}/"
      refute_empty parts, name
      assert_source_component_textures(name, parts)
      parts.each do |part|
        assert part.fetch(:texture).start_with?(prefix), "#{name}/#{part.fetch(:id)}"
      end
    end
  end

  def test_monster_registration_rejects_parts_without_explicit_maps
    @compiler.model(:implicit_monster) do
      part :head, shape: :oval, mesh: :head, at: [0, 1, 0], size: [1, 1, 1], material: :cloth
    end
    error = assert_raises(ArgumentError) do
      @compiler.monster_model(:implicit_monster, of: :implicit_monster)
    end
    assert_match 'implicit_monster/head', error.message
    assert_empty Dir.glob(File.join(ASSETS, 'textures', 'monsters', '*.png'))
  end

  def test_primitive_and_raw_mode
    part = @models.fetch('arena/woodland_clearing').first
    manifest = BattlefieldPreviewAssembly.manifest('terrain', [part], ASSETS, tint: false)
    refute manifest.fetch(:tint)
    terrain = manifest.fetch(:parts).first
    assert_nil terrain.fetch(:obj)
    assert_equal 'plane', terrain.fetch(:shape)
    assert_equal 7, terrain.fetch(:repeat)
    assert_equal File.join(ASSETS, 'materials', 'ground.png'), terrain.fetch(:png)
  end

  private

  def assert_component_textures(model, prefix, roles)
    expected = roles.flat_map do |role, ids|
      ids.map { |id| [id, "#{prefix}/#{role}"] }
    end.to_h
    parts = @models.fetch(model)
    assert_equal expected.size, parts.size, model
    assert_equal expected, parts.to_h { |part| [part.fetch(:id), part.fetch(:texture)] }, model
    assert_source_component_textures(model, parts)
  end

  def assert_source_component_textures(model, parts)
    parts.group_by { |part| part.fetch(:texture) }.each do |key, users|
      assert users.all? { |part| part.fetch(:explicit) }, "#{model} #{key}"
      assert_match %r{\Amonsters/[a-z0-9_]+/[a-z0-9_]+\z}, key, model
      assert_equal 1, users.map { |part| part.fetch(:material) }.uniq.size, key
      meshes = users.map { |part| part.fetch(:mesh) }.uniq
      assert_equal 1, meshes.size, key
      mesh = meshes.first
      assert mesh, key
      if mesh.end_with?('_left', '_right')
        side = mesh.end_with?('_left') ? '0' : '1'
        users.each do |part|
          id = part.fetch(:id)
          assert id.end_with?("_#{side}"), "#{model}/#{id} uses #{mesh}"
        end
      end

      path = File.join(ASSETS, 'textures', "#{key}.png")
      assert File.file?(path), path
      png = File.binread(path)
      assert_equal [64, 64, 8, 6, 0, 0, 0], png.byteslice(16, 13).unpack('NNCCCCC'), key
      width, height, pixels = Manyfold::Atlas.decode(png)
      mask = @uv_masks[mesh] ||= BattlefieldUvCoverage.mask(@mesh_reader.read(mesh), width, height)
      assert_equal pixels, BattlefieldUvCoverage.apply(pixels, mask), key
    end
  end
end

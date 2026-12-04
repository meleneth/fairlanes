# frozen_string_literal: true
require 'minitest/autorun'
require 'tmpdir'
require_relative 'texture_preview_selection'

class TexturePreviewSelectionTest < Minitest::Test
  def setup
    @pair = {mesh: 'head', texture: 'monsters/wolf/muzzle',
             usages: ['wolf/muzzle', 'skin_moss_wolf/skin_muzzle'],
             obj: '/tmp/a b.obj', png: '/tmp/c d.png'}
  end

  def test_filters
    assert TexturePreviewSelection.matches?(@pair, 'mesh:head model:wolf part:muzzle')
    assert TexturePreviewSelection.matches?(@pair, 'kind:monsters !texture:skin')
    refute TexturePreviewSelection.matches?(@pair, 'mesh:arm')
    refute TexturePreviewSelection.matches?(@pair, '!model:wolf')
  end

  def test_state_roundtrip
    Dir.mktmpdir do |dir|
      path = File.join(dir, 'sub', 'state.json')
      assert_nil TexturePreviewSelection.load(path)
      key = TexturePreviewSelection.identity(@pair)
      TexturePreviewSelection.save(path, key)
      assert_equal key, TexturePreviewSelection.load(path)
      File.write(path, '{')
      assert_nil TexturePreviewSelection.load(path)
    end
  end

  def test_command_preserves_paths_and_avoids_invalid_argument
    command = TexturePreviewSelection.command(@pair, '/tmp/scripts')
    refute_includes command, '--no-splash'
    assert_equal ['--', @pair[:obj], @pair[:png]], command.last(3)
  end
end

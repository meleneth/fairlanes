# frozen_string_literal: true
require 'json'
require 'digest'
require 'fileutils'
require 'tempfile'

module TexturePreviewSelection
  module_function

  def identity(pair)
    [pair.fetch(:mesh), pair.fetch(:texture)]
  end

  def state_path(root)
    base = ENV['XDG_STATE_HOME']
    base = File.join(Dir.home, '.local', 'state') if base.nil? || base.empty?
    key = Digest::SHA256.hexdigest(File.realpath(root))[0, 16]
    File.join(base, 'fairlanes', "texture-preview-#{key}.json")
  end

  def load(path)
    value = JSON.parse(File.read(path))
    last = value['last'] if value.is_a?(Hash)
    last if last.is_a?(Array) && last.size == 2 && last.all? { |v| v.is_a?(String) }
  rescue Errno::ENOENT, JSON::ParserError
    nil
  end

  def save(path, last)
    dir = File.dirname(path)
    FileUtils.mkdir_p(dir)
    Tempfile.create('texture-preview', dir) do |file|
      file.write(JSON.generate(last: last))
      file.flush
      File.rename(file.path, path)
    end
  end

  def matches?(pair, query)
    fields = {
      'mesh' => pair.fetch(:mesh),
      'texture' => pair.fetch(:texture),
      'model' => pair.fetch(:usages).map { |u| u.split('/').first }.join(' '),
      'part' => pair.fetch(:usages).map { |u| u.split('/').last }.join(' '),
      'kind' => pair.fetch(:texture).split('/').first
    }
    query.downcase.split.all? do |token|
      exclude = token.start_with?('!')
      token = token.delete_prefix('!')
      field, term = token.split(':', 2)
      found = if term && fields.key?(field)
                fields.fetch(field).downcase.include?(term)
              else
                fields.values.join(' ').downcase.include?(token)
              end
      exclude ? !found : found
    end
  end

  def command(pair, script_dir)
    [ENV.fetch('BLENDER', 'blender'), '--factory-startup',
     '--python-exit-code', '1', '--python', File.join(script_dir, 'preview_texture.py'),
     '--', pair.fetch(:obj), pair.fetch(:png)]
  end
end

# frozen_string_literal: true
require 'json'
require 'tempfile'

module BattlefieldPreviewAssembly
  module_function

  def manifest(name, parts, assets, tint: true)
    {
      schema: 1, name: name, tint: tint,
      parts: parts.map do |part|
        mesh = part[:mesh] && assets.path("mesh", part[:mesh])
        texture = assets.path("texture", part[:texture] || "materials/#{part.fetch(:material)}")
        [mesh, texture].compact.each { |path| raise ArgumentError, "Missing asset #{path}" unless File.file?(path) }
        part.merge(obj: mesh, png: texture)
      end
    }
  end

  def launch(name, parts, assets, script_dir, tint: true)
    Tempfile.create(['fairlanes-model-', '.json']) do |file|
      file.write(JSON.generate(manifest(name, parts, assets, tint: tint)))
      file.flush
      system(ENV.fetch('BLENDER', 'blender'), '--factory-startup',
             '--python-exit-code', '1', '--python', File.join(script_dir, 'preview_model.py'),
             '--', file.path)
    end
  end
end

# frozen_string_literal: true
require 'json'
require 'tempfile'

module BattlefieldPreviewAssembly
  module_function

  def manifest(name, parts, asset_root, tint: true)
    {
      schema: 1, name: name, tint: tint,
      parts: parts.map do |part|
        mesh = part[:mesh] && File.join(asset_root, 'meshes', "#{part[:mesh]}.obj")
        texture = if part[:texture]
                    File.join(asset_root, 'textures', "#{part[:texture]}.png")
                  else
                    File.join(asset_root, 'materials', "#{part.fetch(:material)}.png")
                  end
        [mesh, texture].compact.each { |path| raise ArgumentError, "Missing asset #{path}" unless File.file?(path) }
        part.merge(obj: mesh, png: texture)
      end
    }
  end

  def launch(name, parts, asset_root, script_dir, tint: true)
    Tempfile.create(['fairlanes-model-', '.json']) do |file|
      file.write(JSON.generate(manifest(name, parts, asset_root, tint: tint)))
      file.flush
      system(ENV.fetch('BLENDER', 'blender'), '--factory-startup',
             '--python-exit-code', '1', '--python', File.join(script_dir, 'preview_model.py'),
             '--', file.path)
    end
  end
end

# frozen_string_literal: true
# Generate mesh-local UV wireframes as SVG paint-over guides, outside the atlas.
require 'fileutils'
require_relative 'manyfold_sdk'
require 'manyfold/mesh'
root, output = ARGV
abort 'usage: battlefield_uv_templates.rb MESH_ROOT OUTPUT_DIR' unless ARGV.size == 2
FileUtils.mkdir_p(output)
reader = Manyfold::MeshCompiler.new(root)
Dir.glob(File.join(root, '*.obj')).sort.each do |path|
  name = File.basename(path, '.obj')
  vertices = reader.read(name)
  lines = ['<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="0 0 512 512">',
           '<g fill="none" stroke="#00aaff" stroke-width="0.8">']
  vertices.each_slice(3) do |triangle|
    points = triangle.map { |_, uv, _| uv.map { |v| format('%.4f', v * 511 + 0.5) }.join(',') }
    lines << %(<polygon points="#{points.join(' ')}"/>)
  end
  lines.concat ['</g>', '</svg>']
  File.write(File.join(output, "#{name}.svg"), lines.join("\n") + "\n")
end

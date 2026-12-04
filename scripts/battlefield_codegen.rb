# frozen_string_literal: true
# Host-only scene compiler. No SDL or Ruby runtime dependency in generated data.
require_relative "battlefield_mesh_compiler"

class BattlefieldCompiler
  MATERIALS = %i[ground cloth metal].freeze
  SHAPES = %i[box oval plane].freeze
  def initialize(mesh_root = nil)
    @mesh_reader = BattlefieldMeshCompiler.new(mesh_root) if mesh_root
    @meshes = {}
    @models = {}
    @scenes = {}
    @monster_models = {}
    @formations = {}
  end

  def model(name, &block)
    define(@models, name, &block)
  end

  def monster_model(kind, of:)
    raise ArgumentError, "invalid or duplicate monster mapping" unless kind.to_s.match?(/\A[a-z][a-z0-9_]*\z/) && !@monster_models.key?(kind)
    @models.fetch(of)
    @monster_models[kind] = of
  end

  def scene(name, &block)
    @scene_name = name
    define(@scenes, name, &block)
    @scene_name = nil
    raise ArgumentError, "missing formation #{name}" unless @formations.key?(name)
  end

  def formation(width: 1.0, depth: 1.0)
    raise ArgumentError, 'formation outside scene' unless @scene_name && @parts
    raise ArgumentError, 'duplicate formation' if @formations.key?(@scene_name)
    raise ArgumentError, 'invalid formation scale' unless [width,depth].all? { |v| v.is_a?(Numeric) && v.finite? && v > 0 && v <= 1 } && width*depth >= 0.5
    # Leave an open central combat lane in the shallow perspective view.
    # Offset the rear ranks to keep silhouettes from stacking vertically.
    @formations[@scene_name] = [-1,1].map do |side|
      [4.0,5.8].each_with_index.flat_map do |distance, rank|
        [-1,0,1].map do |column|
          [(column*2.1 + rank*side*0.65)*width,0.065,distance*side*depth]
        end
      end
    end
  end

  def part(name, shape:, at:, size:, material:, tint: [1,1,1], repeat: 1, mesh: nil, texture: nil)
    raise ArgumentError, "part outside definition" unless @parts
    raise ArgumentError, "duplicate part #{name}" if @parts.key?(name)
    raise ArgumentError, "invalid shape/material" unless SHAPES.include?(shape) && MATERIALS.include?(material)
    [at,size,tint].each { |v| raise ArgumentError, "expected finite vec3" unless v.size == 3 && v.all? { |n| n.is_a?(Numeric) && n.finite? } }
    raise ArgumentError, "invalid dimensions" unless size.all?(&:positive?) && repeat.is_a?(Numeric) && repeat.finite? && repeat.positive?
    if mesh
      raise ArgumentError, "mesh root required" unless @mesh_reader
      @meshes[mesh] ||= @mesh_reader.read(mesh)
    end
    if texture && !texture.to_s.match?(/\A[a-z0-9_]+(?:\/[a-z0-9_]+)*\z/)
      raise ArgumentError, "invalid texture key #{texture}"
    end
    @parts[name] = [shape, at, size, material, tint, repeat, mesh, texture]
  end

  def instance(name, of:, at: [0,0,0], facing: 1, overrides: {}, omit: [], palette: nil, texture_prefix: nil)
    raise ArgumentError, "instance outside definition" unless @parts
    raise ArgumentError, "invalid transform" unless [-1,1].include?(facing) && at.size == 3 && at.all? { |n| n.is_a?(Numeric) && n.finite? }
    model = @models.fetch(of)
    raise ArgumentError, "unknown override or omitted part" unless ((overrides.keys + omit) - model.keys).empty?
    model.each do |id, (shape, pos, size, material, tint, repeat, mesh, texture)|
      next if omit.include?(id)
      if texture_prefix
        raise ArgumentError, "texture prefix requires an explicit component map for #{id}" unless texture&.include?('/')
        texture = "#{texture_prefix}/#{File.basename(texture)}"
      end
      part(:"#{name}_#{id}", shape: shape,
           at: [at[0]+pos[0]*facing, at[1]+pos[1], at[2]+pos[2]*facing],
           size: size, material: material, tint: overrides.fetch(id) { palette && !id.to_s.match?(/eye|nose|fang|tusk/) ? tint.zip(palette).map { |a,b| 0.25*a+0.75*b } : tint }, repeat: repeat, mesh: mesh, texture: texture)
    end
  end

  # Source asset inspection uses evaluated declarations, including instances.
  # Do not infer pairs by matching filenames.
  def explicit_texture_pairs
    pairs = Hash.new { |hash, key| hash[key] = [] }
    @models.merge(@scenes).each do |model, parts|
      parts.each do |id, (_, _, _, _, _, _, mesh, texture)|
        next unless mesh && texture
        pairs[[mesh.to_s, texture.to_s]] << "#{model}/#{id}"
      end
    end
    pairs.sort_by { |(mesh, texture), _| [texture, mesh] }.map do |(mesh, texture), usages|
      { mesh: mesh, texture: texture, usages: usages.sort }
    end
  end

  # Expose evaluated model data, not Ruby source parsing or generated C++ parsing.
  def preview_models
    result = {}
    @monster_models.each do |kind, model|
      result["monster/#{kind}"] = preview_parts(@models.fetch(model), "monsters/#{kind}")
    end
    if @models.key?(:chibi)
      result['hero/chibi'] = preview_parts(@models.fetch(:chibi), nil, hero: true)
    end
    @models.each do |name, parts|
      next if name == :chibi
      result["model/#{name}"] = preview_parts(parts, nil, hero: %i[gear_variants hero_details].include?(name))
    end
    @scenes.each do |name, parts|
      result["arena/#{name}"] = preview_parts(parts, nil)
    end
    result.sort.to_h
  end

  def preview_parts(parts, fallback, hero: false)
    parts.map do |id, (shape, at, size, material, tint, repeat, mesh, texture)|
      key = texture || fallback || (hero ? preview_hero_texture(id.to_s, material) : nil)
      { id: id.to_s, shape: shape.to_s, at: at, size: size, material: material.to_s,
        tint: tint, repeat: repeat, mesh: mesh&.to_s, texture: key,
        explicit: !texture.nil? }
    end
  end

  # Legacy renderer fallback only; explicit part keys always take precedence.
  def preview_hero_texture(id, material)
    key = case
          when id == 'head' || id.end_with?('_arm') then 'skin'
          when id.end_with?('_eye') then 'eyes'
          when id.start_with?('hair_') || id == 'beard' then 'hair'
          when id == 'cape' then 'cape'
          when %w[staff bow].include?(id) then 'wood'
          when %w[sword axe sword_guard shield].include?(id) then 'weapon'
          when %w[focus plate_crest leather_buckle robe_sash].include?(id) || id.end_with?('_gem') then 'accent'
          when material == :metal then 'plate'
          when id.start_with?('leather_') || id.end_with?('_boot') then 'leather'
          else 'cloth'
          end
    "characters/#{key}"
  end

  def generate
    raise ArgumentError, "no scenes" if @scenes.empty?
    lines = ['// Generated by battlefield_codegen.rb; do not edit.', '#pragma once',
             '#include <array>', '#include <string_view>', '#include <span>', '#include "fl/monsters/monster_kind.hpp"', 'namespace fl::mobile::battlefield_content {',
             'enum class Shape { Box, Oval, Plane };', 'enum class Material { Ground, Cloth, Metal };',
             'struct MeshVertex { std::array<float,3> position; std::array<float,2> uv; std::array<float,3> normal; };', 'struct Part { std::string_view id; Shape shape; std::array<float,3> at, size; Material material; std::array<float,3> tint; float repeat; std::span<const MeshVertex> mesh; std::string_view texture{}; };']
    @meshes.each do |name, vertices|
      lines << "inline constexpr std::array<MeshVertex, #{vertices.size}> mesh_#{name}{{"
      vertices.each do |position, uv, normal|
        lines << "  {#{vec(position)}, #{vec(uv)}, #{vec(normal)}},"
      end
      lines << '}};'
    end
    @models.merge(@scenes).each do |name, parts|
      lines << "inline constexpr std::array<Part, #{parts.size}> #{name}{{"
      parts.each do |id, (shape, at, size, material, tint, repeat, mesh, texture)|
        lines << "  {\"#{id}\", Shape::#{shape.capitalize}, #{vec(at)}, #{vec(size)}, Material::#{material.capitalize}, #{vec(tint)}, #{number(repeat)}, #{mesh ? "mesh_#{mesh}" : "{}"}, \"#{texture}\"},"
      end
      lines << '}};'
    end
    lines << 'using Formation = std::array<std::array<float,3>,6>;'
    lines << 'struct Arena { std::string_view id; std::span<const Part> scenery; Formation heroes, enemies; };'
    lines << "inline constexpr std::array<Arena, #{@scenes.size}> arenas{{"
    @scenes.each_key do |name|
      heroes, enemies = @formations.fetch(name)
      lines << "  {\"#{name}\", #{name}, Formation{{#{heroes.map { |p| vec(p) }.join(', ')}}}, Formation{{#{enemies.map { |p| vec(p) }.join(', ')}}}},"
    end
    lines << '}};'
    if @models.key?(:scarecrow)
      lines << 'struct GalleryEntry { fl::monster::MonsterKind kind; std::string_view name, texture; };'
      lines << "inline constexpr std::array<GalleryEntry, #{@monster_models.size}> gallery{{"
      @monster_models.each_key do |kind|
        cpp_id = kind.to_s.split('_').map(&:capitalize).join
        lines << "  {fl::monster::MonsterKind::#{cpp_id}, \"#{kind.to_s.split('_').map(&:capitalize).join(' ')}\", \"monsters/#{kind}\"},"
      end
      lines << '}};'
      lines << 'static_assert([] { for (auto kind : fl::monster::all_monster_kinds) { bool found=false; for (const auto& entry : gallery) if (entry.kind==kind) found=true; if (!found) return false; } return true; }(), "Missing battlefield monster model");'
      lines << 'inline constexpr std::span<const Part> monster_parts(fl::monster::MonsterKind kind) {'
      lines << '  switch(kind) {'
      @monster_models.each do |kind, model|
        cpp_id = kind.to_s.split('_').map(&:capitalize).join
        lines << "  case fl::monster::MonsterKind::#{cpp_id}: return #{model};"
      end
      lines << '  default: return scarecrow;'
      lines << '  }'
      lines << '}'
    end
    (lines << '} // namespace fl::mobile::battlefield_content').join("\n") + "\n"
  end

  private

  def define(table, name, &block)
    raise ArgumentError, "invalid/duplicate definition" unless name.to_s.match?(/\A[a-z][a-z0-9_]*\z/) && !table.key?(name) && !@parts
    @parts = {}
    instance_eval(&block)
    raise ArgumentError, "empty definition" if @parts.empty?
    table[name] = @parts
    @parts = nil
  end

  def number(value)
    format('%.8ff', value)
  end

  def vec(values)
    '{' + values.map { |v| number(v) }.join(', ') + '}'
  end
end

if $PROGRAM_NAME == __FILE__
  input, output = ARGV
  abort 'usage: battlefield_codegen.rb INPUT OUTPUT' unless input && output
  compiler = BattlefieldCompiler.new(File.expand_path("../meshes", File.dirname(input)))
  compiler.instance_eval(File.read(input), input)
  generated = compiler.generate
  File.write(output, generated) unless File.exist?(output) && File.read(output) == generated
end

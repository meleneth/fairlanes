# frozen_string_literal: true
# Host-only scene compiler. No SDL or Ruby runtime dependency in generated data.
require_relative "manyfold_sdk"
require_relative "battlefield_asset_sources"
require "manyfold/animation"
require "manyfold/rig_writer"
require_relative "battlefield_animation_coverage"

class BattlefieldCompiler
  include BattlefieldAnimationCoverage
  attr_reader :assets

  MATERIALS = %i[ground cloth metal].freeze
  SHAPES = %i[box oval plane].freeze
  def self.load_asset(path, rig_only: false)
    path = File.expand_path(path)
    compiler = new(assets: BattlefieldAssetSources.new, rig_only: rig_only)
    compiler.instance_eval(File.read(path), path)
    compiler
  end

  def initialize(assets: nil, rig_only: false)
    @assets = assets
    @rig_only = rig_only
    @skeletons, @rigs, @clips, @model_rigs = {}, {}, {}, {}
    @meshes = {}
    @models = {}
    @scenes = {}
    @monster_models = {}
    @formations = {}
  end

  def model(name, &block)
    @model_name = name
    define(@models, name, &block)
    if @model_rigs.key?(name)
      unbound = @models.fetch(name).find { |_, part| part[8].nil? }
      raise ArgumentError, "model #{name}/#{unbound.first}: missing attachment" if unbound
    end
    @model_name = nil
  end

  def skeleton(name, proportions: {}, &block)
    Manyfold::Animation.id(name, 'skeleton')
    if block
      raise ArgumentError, "skeleton #{name}: duplicate or nested declaration" if @parts || @skeletons.key?(name)
      @skeletons[name] = Manyfold::Animation::Skeleton.new(name, &block)
      return
    end
    family = @skeletons.fetch(name) { raise ArgumentError, "model #{@model_name}: unknown skeleton #{name}" }
    raise ArgumentError, "skeleton #{name}: expected one assignment inside a model" unless @model_name && !@model_rigs.key?(@model_name)
    rig = proportions.empty? ? name : @model_name
    joints = family.joints.transform_values { |parent, rest| [parent, rest] }
    proportions.each do |joint, values|
      where = "model #{@model_name}/#{joint}"
      parent, rest = joints.fetch(joint) { raise ArgumentError, "#{where}: unknown proportions joint" }
      joints[joint] = [parent, Manyfold::Animation.transform(values, where, defaults: rest)]
    end
    register_rig(rig, name, joints, family.sockets)
  end

  def import_skeleton(reference, as:)
    id = assets.find(reference, :rig)
    @skeletons[as] = assets.graph.skeletons.fetch(id)
  end

  def import_clips(reference, as:, roles:)
    return unless @rig_only
    id = assets.find(reference, :rig)
    assets.graph.clips_for(id).each do |name, (clip, _)|
      raise ArgumentError, "unexpected rig for #{name}" unless clip.family == as
      register_clip(name, clip, roles[name])
    end
  end

  def import_model(reference, as:)
    id = assets.find(reference, :model)
    definition = assets.graph.models.fetch(id)
    model(as) do
      rig = definition[:rig]
      skeleton(assets.graph.rigs.fetch(rig).first) if rig
      definition.fetch(:parts).each do |name, fields|
        resolved = fields.dup
        %i[mesh texture].each do |kind|
          next unless fields[kind]
          key = fields.fetch(kind).split(":", 2).last.split("/", 2).last
          resolved[kind] = kind == :mesh ? key.to_sym : key
        end
        if resolved[:shape] != :plane && !resolved[:mesh]
          raise ArgumentError, "imported model #{reference}/#{name}: missing cooked mesh source"
        end
        part(name, **resolved)
      end
    end
  end

  # Creature kits are drawn in model space. Describe each joint's absolute
  # pivot and owned parts, then convert pivots to parent-local bind transforms.
  def articulated(family, models, joints)
    pivots = { root: [0, 0, 0] }
    skeleton(family) do
      bone :root
      joints.each do |name, parent, pivot, _|
        relative = pivot.zip(pivots.fetch(parent)).map { |a, b| a - b }
        bone name, parent: parent, translation: relative
        pivots[name] = pivot
      end
    end
    definition = @skeletons.fetch(family)
    models.each do |model|
      raise ArgumentError, "model #{model}: rig already assigned" if @model_rigs.key?(model)
      @model_name = model
      register_rig(family, family, definition.joints, definition.sockets)
      @models.fetch(model).each do |id, part|
        name = id.to_s.delete_prefix("skin_")
        owners = joints.select { |_, _, _, parts| parts === name }
        unless owners.size == 1
          raise ArgumentError, "model #{model}/#{id}: expected one articulated joint, found #{owners.size}"
        end
        part[8] = owners.first.first
        part[9] = Manyfold::Animation::IDENTITY
      end
    end
  ensure
    @model_name = nil
  end

  # Author sparse delta poses by joint. The clip DSL still validates and
  # serializes each channel independently.
  def motion(family, action, duration, tracks, **settings)
    return unless @rig_only
    animation(:"#{family}_#{action}", skeleton: family, duration: duration, **settings) do
      tracks.each do |joint, frames|
        track joint do
          frames.each { |time, values| keyframe(time, **values) }
        end
      end
    end
  end

  def rotate(x, y = 0, z = 0) = { rotation: [x, y, z] }
  def move(x, y, z) = { translation: [x, y, z] }
  def stretch(x, y, z) = { scale: [x, y, z] }
  def neutral = Manyfold::Animation::IDENTITY

  # Pose sheets specify the movement signature. Each joint keeps its
  # authored windup, contact, and overshoot even when it moves on every phase.
  def phrase(family, action, duration, poses, **settings)
    tracks = {}
    poses.each do |time, pose|
      pose.each { |joint, values| (tracks[joint] ||= {})[time] = neutral.merge(values) }
    end
    motion(family, action, duration, tracks, **settings)
  end

  def creature_motion(family, pace:, idle:, alert:, windup:, contact:, settle:,
                      charge:, release:, recoil:, fallen:, ranged: false, support: false, guard: false)
    wind, impact, recover, finish = pace
    phrase family, :idle, 2400, { 750 => idle, 2400 => idle.transform_values { neutral } },
           loop: true, role: :idle, transition: 110
    phrase family, :alert, 2900, { 820 => idle, 1420 => alert, 2900 => alert.transform_values { neutral }
                                                    .merge(idle.transform_values { neutral }) },
           loop: true, transition: 110
    phrase family, :attack, finish, {
      wind => windup, impact => contact, recover => settle,
      finish => [windup, contact, settle].reduce(&:merge).transform_values { neutral }
    }, role: :attack, transition: 55
    phrase family, :cast, finish + 210, {
      wind + 85 => charge, impact + 110 => release, recover + 110 => settle,
      finish + 210 => charge.merge(release).merge(settle).transform_values { neutral }
    }, role: :cast, transition: 65
    phrase family, :hit, 255, { 60 => recoil, 255 => recoil.transform_values { neutral } },
           additive: true, role: :hit, layer: :impact, mask: recoil.transform_values { 1 }, transition: 25
    phrase family, :death, finish + 290, { wind => recoil, finish + 150 => fallen, finish + 290 => fallen },
           role: :death, transition: 55
    phrase family, :evade, 380, {
      70 => recoil.merge(root: move(0.15, -0.045, -0.05)),
      185 => { root: move(0.085, -0.018, 0.025) },
      380 => recoil.merge(root: neutral).transform_values { neutral }
    }, additive: true, layer: :evasion, mask: recoil.transform_values { 0.55 }.merge(root: 1), transition: 30
    if ranged
      phrase family, :ranged, finish, {
        wind => charge, impact => release.merge(root: move(0, 0.025, -0.10)),
        recover => { root: move(0, 0, -0.04) },
        finish => charge.merge(release).merge(root: neutral).transform_values { neutral }
      }, transition: 50
    end
    if support
      lifted = charge.merge(root: move(0, 0.075, 0))
      phrase family, :support, finish + 245, {
        wind + 115 => charge, impact + 185 => lifted, recover + 185 => lifted,
        finish + 245 => lifted.transform_values { neutral }
      }, transition: 65
    end
    if guard
      brace = windup.merge(root: move(0, -0.04, -0.06))
      phrase family, :guard, finish, {
        wind => brace, recover => brace, finish => brace.transform_values { neutral }
      }, transition: 50
    end

  end

  def creature_catalog(path)
    instance_eval(File.read(path), path)
  end

  # Mesh generation needs the rig and bindings, while separately authored
  # clips only affect ozz assets. Inline clip declarations are also supported.
  def animation_catalog(path)
    instance_eval(File.read(path), path) if @rig_only
  end

  def animation(name, skeleton:, role: nil, **settings, &block)
    where = "animation #{name}"
    Manyfold::Animation.id(name, where)
    family = @skeletons.fetch(skeleton) { raise ArgumentError, "#{where}: unknown skeleton #{skeleton}" }
    clip = Manyfold::Animation::Clip.new(name, skeleton, family, **settings, &block)
    register_clip(name, clip, role)
  end

  def register_clip(name, clip, role)
    where = "animation #{name}"
    raise ArgumentError, "#{where}: duplicate clip" if @clips.key?(name)
    if role && !%i[idle attack cast death hit].include?(role)
      raise ArgumentError, "#{where}: unknown playback role #{role}"
    end
    if role && ((role == :hit) != clip.additive? || (role == :idle) != clip.loop)
      raise ArgumentError, "#{where}: role #{role} has incompatible looping or layer"
    end
    if role && @clips.values.any? { |other, key| other.family == clip.family && key == role && other.layer == clip.layer }
      raise ArgumentError, "#{where}: duplicate #{role} role in #{clip.layer}"
    end
    @clips[name] = [clip, role]
  end

  # Versioned, deterministic input for the native ozz compiler. Tracks follow
  # skeleton declaration order here and are remapped to ozz joint indices there.
  def generate_rigs
    Manyfold::RigWriter.generate_rigs(@rigs, @clips)
  end

  def monster_model(kind, of:)
    raise ArgumentError, "invalid or duplicate monster mapping" unless kind.to_s.match?(/\A[a-z][a-z0-9_]*\z/) && !@monster_models.key?(kind)
    @models.fetch(of).each do |id, (_, _, _, _, _, _, mesh, texture)|
      raise ArgumentError, "monster #{kind}/#{id} requires a source mesh and explicit texture" unless mesh && texture
    end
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
      [4.0,6.43].each_with_index.flat_map do |distance, rank|
        [-1,0,1].map do |column|
          [(column*2.625 + rank*side*0.85)*width,0.065,distance*side*depth]
        end
      end
    end
  end

  def part(name, shape:, at:, size:, material:, tint: [1,1,1], repeat: 1, mesh: nil, texture: nil, attach_to: nil, offset: {}, space: :model)
    raise ArgumentError, "part outside definition" unless @parts
    raise ArgumentError, "duplicate part #{name}" if @parts.key?(name)
    raise ArgumentError, "invalid shape/material" unless SHAPES.include?(shape) && MATERIALS.include?(material)
    [at,size,tint].each { |v| raise ArgumentError, "expected finite vec3" unless v.size == 3 && v.all? { |n| n.is_a?(Numeric) && n.finite? } }
    raise ArgumentError, "invalid dimensions" unless size.all?(&:positive?) && repeat.is_a?(Numeric) && repeat.finite? && repeat.positive?
    if mesh
      raise ArgumentError, "mesh sources required" unless assets
      @meshes[mesh] ||= assets.read_mesh(mesh) unless @rig_only
    end
    if texture && !texture.to_s.match?(/\A[a-z0-9_]+(?:\/[a-z0-9_]+)*\z/)
      raise ArgumentError, "invalid texture key #{texture}"
    end
    rig = @model_rigs[@model_name]
    where = "model #{@model_name}/#{name}"
    if rig
      _, joints, sockets = @rigs.fetch(rig)
      unless joints.key?(attach_to) || sockets.key?(attach_to)
        raise ArgumentError, "#{where}: invalid attachment #{attach_to.inspect}"
      end
    elsif attach_to || !offset.empty? || space != :model
      raise ArgumentError, "#{where}: attachment requires a skeleton"
    end
    raise ArgumentError, "#{where}: invalid attachment space #{space}" unless %i[model socket].include?(space)
    local = Manyfold::Animation.transform(offset, "#{where}/offset") if rig
    @parts[name] = [shape, at, size, material, tint, repeat, mesh, texture, attach_to, local, space]
  end

  def instance(name, of:, at: [0,0,0], facing: 1, overrides: {}, omit: [], palette: nil, texture_prefix: nil)
    raise ArgumentError, "instance outside definition" unless @parts
    raise ArgumentError, "invalid transform" unless [-1,1].include?(facing) && at.size == 3 && at.all? { |n| n.is_a?(Numeric) && n.finite? }
    model = @models.fetch(of)
    raise ArgumentError, "unknown override or omitted part" unless ((overrides.keys + omit) - model.keys).empty?
    if (rig = @model_rigs[of]) && @model_name
      current = @model_rigs[@model_name]
      if current && @rigs.fetch(current).first != @rigs.fetch(rig).first
        raise ArgumentError, "model #{@model_name}: incompatible instance skeleton for #{of}"
      end
      @model_rigs[@model_name] ||= rig
    end
    model.each do |id, (shape, pos, size, material, tint, repeat, mesh, texture, joint, local, space)|
      next if omit.include?(id)
      if texture_prefix
        raise ArgumentError, "texture prefix requires an explicit component map for #{id}" unless texture&.include?('/')
        texture = "#{texture_prefix}/#{File.basename(texture)}"
      end
      part(:"#{name}_#{id}", shape: shape,
           at: [at[0]+pos[0]*facing, at[1]+pos[1], at[2]+pos[2]*facing],
           size: size, material: material, tint: overrides.fetch(id) { palette && !id.to_s.match?(/eye|nose|fang|tusk/) ? tint.zip(palette).map { |a,b| 0.25*a+0.75*b } : tint }, repeat: repeat, mesh: mesh, texture: texture,
           attach_to: @model_rigs[@model_name] ? joint : nil,
           offset: @model_rigs[@model_name] ? local : {}, space: @model_rigs[@model_name] ? space : :model)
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
      result["monster/#{kind}"] = preview_parts(@models.fetch(model))
    end
    if @models.key?(:chibi)
      result['hero/chibi'] = preview_parts(@models.fetch(:chibi))
    end
    @models.each do |name, parts|
      next if name == :chibi
      result["model/#{name}"] = preview_parts(parts, hero: name == :hero_details)
    end
    @scenes.each do |name, parts|
      result["arena/#{name}"] = preview_parts(parts)
    end
    result.sort.to_h
  end

  def preview_parts(parts, hero: false)
    parts.map do |id, (shape, at, size, material, tint, repeat, mesh, texture)|
      key = texture || (hero ? preview_hero_texture(id.to_s) : nil)
      { id: id.to_s, shape: shape.to_s, at: at, size: size, material: material.to_s,
        tint: tint, repeat: repeat, mesh: mesh&.to_s, texture: key,
        explicit: !texture.nil? }
    end
  end

  # Generic art for accessories that have no dedicated component map yet.
  def preview_hero_texture(id)
    key = case
          when id.start_with?('hair_') || id == 'beard' then 'hair'
          when %w[plate_crest leather_buckle robe_sash].include?(id) || id.end_with?('_gem') then 'accent'
          when id == 'leather_belt' then 'leather'
          else 'cloth'
          end
    "characters/#{key}"
  end

  def generate
    raise ArgumentError, "no scenes" if @scenes.empty?
    lines = ['// Generated by battlefield_codegen.rb; do not edit.', '#pragma once',
             '#include <array>', '#include <string_view>', '#include <span>', '#include "fl/monsters/monster_kind.hpp"', 'namespace fl::mobile::battlefield_content {',
             'enum class Shape { Box, Oval, Plane };', 'enum class Material { Ground, Cloth, Metal };',
             'struct MeshVertex { std::array<float,3> position; std::array<float,2> uv; std::array<float,3> normal; };', 'struct Part { std::string_view id; Shape shape; std::array<float,3> at, size; Material material; std::array<float,3> tint; float repeat; std::span<const MeshVertex> mesh; std::string_view texture{}; std::string_view attachment{}; std::array<float,10> offset{0,0,0,0,0,0,1,1,1,1}; bool socket_space{}; };']
    @meshes.each do |name, vertices|
      lines << "inline constexpr std::array<MeshVertex, #{vertices.size}> mesh_#{name}{{"
      vertices.each do |position, uv, normal|
        lines << "  {#{vec(position)}, #{vec(uv)}, #{vec(normal)}},"
      end
      lines << '}};'
    end
    @models.merge(@scenes).each do |name, parts|
      lines << "inline constexpr std::array<Part, #{parts.size}> #{name}{{"
      parts.each do |id, (shape, at, size, material, tint, repeat, mesh, texture, attachment, offset, space)|
        binding = offset ? %Q{, "#{attachment}", #{vec(Manyfold::RigWriter.rig_transform(offset))}, #{space == :socket}} : ""
        lines << "  {\"#{id}\", Shape::#{shape.capitalize}, #{vec(at)}, #{vec(size)}, Material::#{material.capitalize}, #{vec(tint)}, #{number(repeat)}, #{mesh ? "mesh_#{mesh}" : "{}"}, \"#{texture}\"#{binding}},"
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
    @model_rigs.each do |name, rig|
      lines << %Q{inline constexpr std::string_view #{name}_rig = "#{rig}";}
    end
    if @models.key?(:scarecrow)
      lines << 'struct GalleryEntry { fl::monster::MonsterKind kind; std::string_view name; };'
      lines << "inline constexpr std::array<GalleryEntry, #{@monster_models.size}> gallery{{"
      @monster_models.each_key do |kind|
        cpp_id = kind.to_s.split('_').map(&:capitalize).join
        lines << "  {fl::monster::MonsterKind::#{cpp_id}, \"#{kind.to_s.split('_').map(&:capitalize).join(' ')}\"},"
      end
      lines << '}};'
      lines << 'static_assert([] { for (auto kind : fl::monster::all_monster_kinds) { bool found=false; for (const auto& entry : gallery) if (entry.kind==kind) found=true; if (!found) return false; } return true; }(), "Missing battlefield monster model");'
      lines << 'inline constexpr std::string_view monster_rig(fl::monster::MonsterKind kind) {'
      lines << '  switch(kind) {'
      @monster_models.each do |kind, model|
        next unless @model_rigs.key?(model)
        cpp_id = kind.to_s.split('_').map(&:capitalize).join
        lines << "  case fl::monster::MonsterKind::#{cpp_id}: return #{model}_rig;"
      end
      lines << '  default: return {};'
      lines << '  }'
      lines << '}'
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

  def register_rig(rig, family, joints, sockets)
    definition = [family, joints, sockets]
    if @rigs.key?(rig) && @rigs[rig] != definition
      raise ArgumentError, "model #{@model_name}: incompatible rig identifier #{rig}"
    end
    @rigs[rig] = definition
    @model_rigs[@model_name] = rig
  end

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
  if ARGV == ["--texture-inputs"]
    puts JSON.generate(BattlefieldAssetSources.new.texture_inputs)
    exit
  end
  actions = !!ARGV.delete('--actions')
  rig_only = !!ARGV.delete('--rigs') || actions
  input, output = ARGV
  abort 'usage: battlefield_codegen.rb [--rigs|--actions] ASSET_RB OUTPUT' unless input && output
  compiler = BattlefieldCompiler.load_asset(input, rig_only: rig_only)
  generated = if actions
                $LOAD_PATH.unshift(File.expand_path("../ruby/fairlanes_content/lib", __dir__))
                require "fairlanes_content"
                content = FairlanesContent::DeclarationSet.load_file(File.expand_path("fairlanes_content_declarations.rb", __dir__))
                compiler.generate_actions(content)
              elsif rig_only
                compiler.generate_rigs
              else
                compiler.generate
              end
  File.write(output, generated) unless File.exist?(output) && File.read(output) == generated
end

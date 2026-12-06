# frozen_string_literal: true

require_relative "manyfold_sdk"
require "manyfold/repositories"

# The existing battlefield outputs use stable, unqualified mesh and atlas keys.
# Adapt the explicit asset closure to that interface, rejecting key collisions.
class BattlefieldAssetSources
  MANIFEST = File.expand_path("../Manyfoldfile", __dir__)

  attr_reader :graph

  def initialize
    @repositories = Manyfold::Repositories.new(MANIFEST)
    @repositories.resolve(reproducible: ENV["MANYFOLD_REPRODUCIBLE"] == "1")
    @graph = @repositories.graph
    @sources = {}
    @graph.manifest.fetch(:assets).each do |node|
      id = node.fetch(:id)
      next unless @graph.sources.key?(id)
      kind, name = id.split(":", 2)
      _, key = name.split("/", 2)
      table = @sources[kind] ||= {}
      raise Manyfold::Error, "duplicate battlefield #{kind} key #{key}" if table.key?(key)
      table[key] = id
    end
  end

  def find(reference, kind)
    @graph.find(reference, aliases: @repositories.aliases, kind: kind)
  end

  def path(kind, key)
    @graph.sources.fetch(@sources.fetch(kind).fetch(key.to_s))
  end

  def read_mesh(key)
    source = path("mesh", key)
    Manyfold::MeshCompiler.new(File.dirname(source)).read(File.basename(source, ".obj"))
  end

  def texture_inputs
    keys = @sources.fetch("texture").keys.sort
    materials, atlas = keys.partition { |key| key.start_with?("materials/") }
    {
      materials: materials.to_h { |key| [key.delete_prefix("materials/"), path("texture", key)] },
      atlas: atlas.to_h { |key| [key, path("texture", key)] }
    }
  end

  def mesh_keys
    @sources.fetch("mesh").keys.sort
  end

  def editable_texture?(key)
    id = @sources.fetch("texture").fetch(key)
    package = @repositories.packages.fetch(id.split(":", 2).last.split("/", 2).first)
    !package.revision || package.override
  end
end

# frozen_string_literal: true
require "minitest/autorun"
require_relative "mobile_layout_codegen"

class MobileLayoutCompilerTest < Minitest::Test
  def setup
    @compiler = MobileLayoutCompiler.new
    @compiler.instance_eval(File.read(File.join(__dir__, "mobile_layouts.rb")))
  end

  def test_named_screen
    @compiler.screen(:example, components: %i[body back]) do
      %i[portrait wide].each do |orientation|
        layout(orientation) do
          column do
            component :body, flex: 1
            component :back, min: 40
          end
        end
      end
    end
    output = @compiler.generate
    assert_includes output, "struct ExampleRegions"
    assert_includes output, "example_wide(Rect bounds)"
    assert_equal output, @compiler.generate
  end

  def test_unknown_component
    assert_raises(ArgumentError) do
      @compiler.screen(:example, components: [:body]) do
        layout(:portrait) { column { component :unknown } }
      end
    end
  end

  def test_missing_orientation
    assert_raises(ArgumentError) do
      @compiler.screen(:example, components: [:body]) do
        layout(:portrait) { column { component :body } }
      end
    end
  end
  def test_existing_generated_output_is_unchanged
    assert_equal File.binread(File.join(__dir__, "../src/mobile/generated/combat_layout.hpp")), @compiler.generate
  end

  def test_repeated_nested_compositions
    @compiler.instance_eval do
      composition :panel do
        column gap: 4 do
          component :status, min: 20
          component :log, flex: 1
        end
      end
      composition(:group) { row { instance :party, of: :panel, flex: 1 } }
      screen :dashboard do
        layout :portrait do
          column do
            instance :alpha, of: :group, flex: 1
            instance :bravo, of: :group, flex: 2
          end
        end
        layout :wide do
          row do
            instance :bravo, of: :group, flex: 2
            instance :alpha, of: :group, flex: 1
          end
        end
      end
    end
    output = @compiler.generate
    assert_equal output, @compiler.generate
    %w[alpha_party_status alpha_party_log bravo_party_status bravo_party_log].each do |name|
      assert_includes output, "#{name}{}"
      assert_equal 2, output.scan("out.#{name} =").size
    end
    assert_includes output, "Track{0, 1}, Track{0, 2}"
  end

  def test_duplicate_expanded_identity
    assert_raises(ArgumentError) do
      @compiler.instance_eval do
        composition(:panel) { column { component :log } }
        screen :dashboard do
          layout :portrait do
            column do
              instance :alpha, of: :panel
              component :alpha_log
            end
          end
        end
      end
    end
  end

  def test_orientation_identity_mismatch
    assert_raises(ArgumentError) do
      @compiler.screen(:dashboard) do
        layout(:portrait) { column { component :alpha } }
        layout(:wide) { row { component :bravo } }
      end
    end
  end

  def test_unknown_composition
    assert_raises(ArgumentError) do
      @compiler.composition(:panel) { column { instance :child, of: :panel } }
    end
  end

end

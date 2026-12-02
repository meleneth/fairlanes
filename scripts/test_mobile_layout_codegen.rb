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
end

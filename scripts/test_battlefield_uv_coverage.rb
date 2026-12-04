# frozen_string_literal: true
require 'minitest/autorun'
require_relative 'battlefield_uv_coverage'

class BattlefieldUvCoverageTest < Minitest::Test
  def vertices(points)
    points.map { |uv| [[0,0,0],uv,[0,1,0]] }
  end

  def test_triangle_and_winding
    triangle = [[0,0],[1,0],[0,1]]
    mask = BattlefieldUvCoverage.mask(vertices(triangle),4,4)
    assert_equal [true,true,true,true,true,true,true,false,true,true,false,false,true,false,false,false],mask
    assert_equal mask,BattlefieldUvCoverage.mask(vertices(triangle.reverse),4,4)
  end

  def test_unused_pixels_are_canonical_transparent
    color = [100,80,60,255].pack('C4')
    source = color*2
    assert_equal color+"\0".b*4,BattlefieldUvCoverage.apply(source,[true,false])
    assert_equal color*2,source
  end

  def test_rejects_holes_in_ordinary_surfaces
    assert_raises(ArgumentError) { BattlefieldUvCoverage.apply("\0".b*4,[true]) }
  end
end

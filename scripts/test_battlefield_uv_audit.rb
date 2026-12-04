# frozen_string_literal: true
require 'minitest/autorun'
require_relative 'battlefield_uv_audit'
class BattlefieldUvAuditTest < Minitest::Test
  def vertices(*triangles)
    triangles.flatten(1).map { |uv| [[0,0,0],uv,[0,1,0]] }
  end
  def test_shared_edge_is_legal
    assert_empty BattlefieldUvAudit.issues(vertices([[0,0],[1,0],[0,1]],[[1,0],[1,1],[0,1]]))
  end
  def test_overlapping_interiors_even_with_opposite_winding
    a = [[0,0],[1,0],[0,1]]
    b = [[0.1,0.1],[0.1,0.3],[0.3,0.1]]
    assert_equal 1, BattlefieldUvAudit.issues(vertices(a,b)).grep(/overlapping/).size
  end
  def test_invalid_and_degenerate
    assert_equal 2, BattlefieldUvAudit.issues(vertices([[0,0],[1.1,0],[0.5,0]])).size
  end
end

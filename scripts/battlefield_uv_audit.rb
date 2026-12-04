# frozen_string_literal: true
# Exact positive-area intersection test for UV triangles. Shared edges and
# vertices are legal; overlapping interiors are not.
module BattlefieldUvAudit
  EPSILON = 1e-9
  module_function

  def cross(a,b,c)
    (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
  end

  def area(poly)
    return 0.0 if poly.size < 3
    poly.each_index.sum { |i| a,b=poly[i],poly[(i+1)%poly.size]; a[0]*b[1]-a[1]*b[0] }.abs*0.5
  end

  def intersection(subject, clip)
    orientation = cross(*clip).positive? ? 1 : -1
    result = subject
    clip.each_index do |i|
      a,b = clip[i],clip[(i+1)%clip.size]
      input = result
      result = []
      break if input.empty?
      previous = input.last
      pd = orientation*cross(a,b,previous)
      input.each do |current|
        cd = orientation*cross(a,b,current)
        if (pd >= 0) != (cd >= 0)
          t = pd/(pd-cd)
          result << previous.zip(current).map { |p,c| p+(c-p)*t }
        end
        result << current if cd >= 0
        previous,pd = current,cd
      end
    end
    area(result)
  end

  def issues(vertices)
    triangles = vertices.each_slice(3).map { |triangle| triangle.map { |_,uv,_| uv } }
    problems = []
    bounds = triangles.map do |triangle|
      xs,ys = triangle.transpose
      [xs.min,ys.min,xs.max,ys.max]
    end
    triangles.each_with_index do |triangle,i|
      problems << "triangle #{i+1}: UV outside unit square" if triangle.flatten.any? { |v| !v.between?(0,1) }
      problems << "triangle #{i+1}: degenerate UV" if area(triangle) <= EPSILON
    end
    triangles.each_index do |i|
      (i+1...triangles.size).each do |j|
        a,b = bounds[i],bounds[j]
        next if a[2] <= b[0] || b[2] <= a[0] || a[3] <= b[1] || b[3] <= a[1]
        if intersection(triangles[i],triangles[j]) > EPSILON
          problems << "triangles #{i+1}, #{j+1}: overlapping UV interiors"
        end
      end
    end
    problems
  end
end

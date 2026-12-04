# frozen_string_literal: true
# Pixel-center rasterization using the renderer's top-down UV convention.
module BattlefieldUvCoverage
  module_function

  def edge(a, b, x, y)
    (b[0]-a[0])*(y-a[1]) - (b[1]-a[1])*(x-a[0])
  end

  def mask(vertices, width, height)
    raise ArgumentError, 'invalid dimensions' unless width.positive? && height.positive?
    coverage = Array.new(width*height, false)
    vertices.each_slice(3) do |triangle|
      a,b,c = triangle.map { |_,uv,_| [uv[0]*width, uv[1]*height] }
      area = edge(a,b,*c)
      next if area.abs < 1e-12
      left = ([a[0],b[0],c[0]].min-0.5).ceil.clamp(0,width-1)
      right = ([a[0],b[0],c[0]].max-0.5).floor.clamp(0,width-1)
      top = ([a[1],b[1],c[1]].min-0.5).ceil.clamp(0,height-1)
      bottom = ([a[1],b[1],c[1]].max-0.5).floor.clamp(0,height-1)
      (top..bottom).each do |y|
        (left..right).each do |x|
          edges = [edge(a,b,x+0.5,y+0.5),edge(b,c,x+0.5,y+0.5),edge(c,a,x+0.5,y+0.5)]
          coverage[y*width+x] = true if edges.all? { |e| e*area >= -1e-9 }
        end
      end
    end
    coverage
  end

  def apply(source, coverage)
    raise ArgumentError, 'coverage size mismatch' unless source.bytesize == coverage.size*4
    result = source.dup
    coverage.each_with_index do |covered,i|
      if covered
        raise ArgumentError, "nonopaque painted texel #{i}" unless source.getbyte(i*4+3) == 255
      else
        result[i*4,4] = "\0".b*4
      end
    end
    result
  end
end

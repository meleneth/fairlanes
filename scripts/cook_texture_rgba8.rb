# frozen_string_literal: true

require_relative 'manyfold_sdk'
require 'manyfold/atlas'

abort "usage: #{$PROGRAM_NAME} INPUT.png OUTPUT.rgba8" unless ARGV.size == 2

input, output = ARGV
width, height, pixels = Manyfold::Atlas.decode(File.binread(input))
# Two little-endian uint32 dimensions followed by tightly packed RGBA8 rows.
File.binwrite(output, [width, height].pack('V2') + pixels)

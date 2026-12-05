# frozen_string_literal: true

source = ENV.fetch('FAIRLANES_MANYFOLD_SOURCE_DIR') { File.expand_path('../../manyfold', __dir__) }
library = File.join(source, 'ruby/lib')
unless File.file?(File.join(library, 'manyfold/mesh.rb'))
  abort 'Set FAIRLANES_MANYFOLD_SOURCE_DIR to a Manyfold checkout or place it beside Fairlanes'
end
$LOAD_PATH.unshift(library)

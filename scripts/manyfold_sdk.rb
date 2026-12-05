# frozen_string_literal: true

FAIRLANES_MANYFOLD_SOURCE = ENV.fetch('FAIRLANES_MANYFOLD_SOURCE_DIR') { File.expand_path('../../manyfold', __dir__) }
library = File.join(FAIRLANES_MANYFOLD_SOURCE, 'ruby/lib')
unless File.file?(File.join(library, 'manyfold/mesh.rb'))
  abort 'Set FAIRLANES_MANYFOLD_SOURCE_DIR to a Manyfold checkout or place it beside Fairlanes'
end
$LOAD_PATH.unshift(library)

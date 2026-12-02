# frozen_string_literal: true

layout :portrait do
  column gap: 4 do
    row min: 32, gap: 4 do
      component :title, min: 100, flex: 1
      component :village, min: 82
      component :settings, min: 34
    end
    component :party_tabs, min: 38
    row min: 70, gap: 4 do
      component :status, flex: 1
      component :towers, min: 82
    end
    row min: 299, flex: 1, gap: 8 do
      component :heroes, flex: 1
      component :enemies, flex: 1
    end
    component :log, min: 88, flex: 2
    component :autoplay, min: 40
    component :footer, min: 12
  end
end

layout :wide do
  column gap: 4 do
    row min: 32, gap: 4 do
      component :title, min: 100, flex: 1
      component :village, min: 82
      component :settings, min: 34
    end
    component :party_tabs, min: 38
    row min: 351, flex: 1, gap: 8 do
      column min: 336, flex: 2, gap: 4 do
        row min: 48, gap: 4 do
          component :status, flex: 1
          component :towers, min: 82
        end
        row min: 299, flex: 1, gap: 8 do
          component :heroes, flex: 1
          component :enemies, flex: 1
        end
      end
      component :log, min: 200, flex: 1
    end
    component :autoplay, min: 40
    component :footer, min: 12
  end
end

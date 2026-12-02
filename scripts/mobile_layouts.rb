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

screen :character, components: %i[summary equipment skills back] do
  layout :portrait do
    column gap: 4 do
      component :summary, min: 112
      component :equipment, min: 294, flex: 2
      component :skills, min: 110, flex: 1
      component :back, min: 40
    end
  end
  layout :wide do
    column gap: 4 do
      row min: 330, flex: 1, gap: 8 do
        column min: 280, flex: 1, gap: 4 do
          component :summary, min: 112
          component :skills, min: 110, flex: 1
        end
        component :equipment, min: 344, flex: 1
      end
      component :back, min: 40
    end
  end
end

screen :equipment, components: %i[summary items pages back] do
  layout :portrait do
    column gap: 4 do
      component :summary, min: 104
      component :items, min: 360, flex: 1
      component :pages, min: 40
      component :back, min: 40
    end
  end
  layout :wide do
    column gap: 4 do
      row min: 360, flex: 1, gap: 8 do
        component :summary, min: 240, flex: 1
        component :items, min: 344, flex: 2
      end
      component :pages, min: 40
      component :back, min: 40
    end
  end
end

screen :skills, components: %i[summary items details commands pages back] do
  layout :portrait do
    column gap: 4 do
      component :summary, min: 58
      component :items, min: 220, flex: 1
      component :details, min: 142, flex: 1
      component :commands, min: 40
      component :pages, min: 40
      component :back, min: 40
    end
  end
  layout :wide do
    column gap: 4 do
      component :summary, min: 58
      row min: 240, flex: 1, gap: 8 do
        component :items, min: 300, flex: 1
        component :details, min: 300, flex: 1
      end
      component :commands, min: 40
      component :pages, min: 40
      component :back, min: 40
    end
  end
end

screen :settings, components: %i[title speed_summary speeds note update feedback debug diagnostics back] do
  layout :portrait do
    column gap: 4 do
      component :title, min: 32
      component :speed_summary, min: 40
      component :speeds, min: 100, flex: 1
      component :note, min: 24
      component :update, min: 40
      component :feedback, min: 24
      component :debug, min: 40
      component :diagnostics, min: 130, flex: 1
      component :back, min: 40
    end
  end
  layout :wide do
    column gap: 4 do
      component :title, min: 32
      row min: 320, flex: 1, gap: 8 do
        column flex: 1, gap: 4 do
          component :speed_summary, min: 40
          component :speeds, min: 100, flex: 1
          component :note, min: 24
        end
        column flex: 1, gap: 4 do
          component :update, min: 40
          component :feedback, min: 24
          component :debug, min: 40
          component :diagnostics, min: 130, flex: 1
        end
      end
      component :back, min: 40
    end
  end
end

screen :towers, components: %i[summary biomes destination floor_step floor_presets confirm feedback back] do
  layout :portrait do
    column gap: 4 do
      component :summary, min: 40
      component :biomes, min: 260, flex: 1
      component :destination, min: 20
      component :floor_step, min: 44
      component :floor_presets, min: 44
      component :confirm, min: 44
      component :feedback, min: 20
      component :back, min: 40
    end
  end
  layout :wide do
    column gap: 4 do
      component :summary, min: 40
      row min: 280, flex: 1, gap: 8 do
        component :biomes, min: 330, flex: 1
        column min: 330, flex: 1, gap: 4 do
          component :destination, min: 20
          component :floor_step, min: 44
          component :floor_presets, min: 44
          component :confirm, min: 44
          component :feedback, min: 20, flex: 1
        end
      end
      component :back, min: 40
    end
  end
end

screen :village, components: %i[summary commands back] do
  layout :portrait do
    column gap: 4 do
      component :summary, min: 48
      component :commands, min: 250, flex: 1
      component :back, min: 40
    end
  end
  layout :wide do
    column gap: 4 do
      component :summary, min: 48
      component :commands, min: 250, flex: 1
      component :back, min: 40
    end
  end
end

screen :dialogue, components: %i[summary text items pages back] do
  layout :portrait do
    column gap: 4 do
      component :summary, min: 40
      component :text, min: 60
      component :items, min: 300, flex: 1
      component :pages, min: 40
      component :back, min: 40
    end
  end
  layout :wide do
    column gap: 4 do
      component :summary, min: 40
      row min: 300, flex: 1, gap: 8 do
        component :text, min: 240, flex: 1
        component :items, min: 340, flex: 2
      end
      component :pages, min: 40
      component :back, min: 40
    end
  end
end

screen :recruitment, components: %i[summary items pages back] do
  layout :portrait do
    column gap: 4 do
      component :summary, min: 40
      component :items, min: 360, flex: 1
      component :pages, min: 40
      component :back, min: 40
    end
  end
  layout :wide do
    column gap: 4 do
      component :summary, min: 40
      component :items, min: 360, flex: 1
      component :pages, min: 40
      component :back, min: 40
    end
  end
end

screen :objectives, components: %i[summary items pages back] do
  layout :portrait do
    column gap: 4 do
      component :summary, min: 40
      component :items, min: 360, flex: 1
      component :pages, min: 40
      component :back, min: 40
    end
  end
  layout :wide do
    column gap: 4 do
      component :summary, min: 40
      component :items, min: 360, flex: 1
      component :pages, min: 40
      component :back, min: 40
    end
  end
end

screen :log, components: %i[summary body controls back footer] do
  layout :portrait do
    column gap: 4 do
      component :summary, min: 36
      component :body, min: 140, flex: 1
      component :controls, min: 40
      component :back, min: 40
      component :footer, min: 16
    end
  end
  layout :wide do
    column gap: 4 do
      component :summary, min: 36
      component :body, min: 140, flex: 1
      row min: 40, gap: 8 do
        component :controls, flex: 2
        component :back, flex: 1
      end
      component :footer, min: 16
    end
  end
end

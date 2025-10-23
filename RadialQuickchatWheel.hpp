#ifndef __RADIALQUICKCHATWHEEL_HPP__
#define __RADIALQUICKCHATWHEEL_HPP__

#include <memory>

#include "bakkesmod/plugin/bakkesmodplugin.h"
#include "bakkesmod/plugin/pluginsettingswindow.h"
#include "bakkesmod/plugin/pluginwindow.h"

#include "imgui.h"
#include "imgui_internal.h"

// #include "bm_helper.h"
// #include "imgui_helper.h"

#include "PersistentManagedCVarStorage.hpp"

// registerCvar([req] name,[req] default_value,[req] description, searchable, has_min,
// min, has_max, max, save_to_cfg)
#define LIST_OF_PLUGIN_CVARS X(enabled, "1", "Sets the plugin to be enabled", false)

#include "CVarManager.hpp"

class RadialQuickchatWheel :
      public BakkesMod::Plugin::BakkesModPlugin,
      public BakkesMod::Plugin::PluginSettingsWindow,
      public BakkesMod::Plugin::PluginWindow {
private:
      // custom structures
      struct a {
            uintptr_t s;
            uint32_t  c;
            uint32_t  m;
      };
      struct b {
            unsigned char _[0x14 + 0x98];
            a             a;
      };

      struct c {
            int32_t       g;
            unsigned char _[0xC];
            a             a;
      };

      const ImColor col_white = ImColor {
            ImVec4 {1.0f, 1.0f, 1.0f, 1.0f}
      };

      // data members
      std::unique_ptr<PersistentManagedCVarStorage> cvar_storage;

      bool                      plugin_enabled = false;
      std::vector<std::wstring> quickchats {16, L"THIS IS A TEST!"};

      // helper functions
      void init_cvars();
      void init_hooked_events();

      void enable_plugin();
      void disable_plugin();

      bool             m_fWindowOpen = true;
      ImVec2           m_windowSize, m_windowPosition, m_displaySize;
      float            m_finalScale, m_scale = 4.375f, m_radius;
      bool             m_lockPos     = false;
      ImGuiWindowFlags m_windowFlags = ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoDecoration;

      std::map<std::string, float> moves;
      enum class CDIR { UP, RIGHT, DOWN, LEFT, NONE } dir;

public:
      // honestly, for the sake of inheritance,
      // the member access in this class doesn't matter.
      // (since it's not expected to be inherited from)

      void onLoad() override;
      void onUnload() override;

      void        RenderSettings() override;
      std::string GetPluginName() override;
      void        SetImGuiContext(uintptr_t ctx) override;

      // the overlay for the wheel
      void        OnOpen() override;
      void        OnClose() override;
      void        Render() override;
      std::string GetMenuName() override;
      std::string GetMenuTitle() override;
      bool        IsActiveOverlay() override;
      bool        ShouldBlockInput() override;
};

#endif

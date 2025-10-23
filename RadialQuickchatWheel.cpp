#include "RadialQuickchatWheel.hpp"

#include "Windows.h"  // IWYU pragma: keep

#include "shellapi.h"

#include "imgui.h"
#include "imgui_internal.h"

#include "CVarManager.hpp"
#include "HookedEvents.hpp"
#include "Logger.hpp"
#include "PersistentManagedCVarStorage.hpp"

#include "version.h"

#include <numbers>

float to_radians(int deg) {
      return deg * (std::numbers::pi_v<float> / 180.f);
}

int to_degrees(float rad) {
      return static_cast<int>(rad * (180.f / std::numbers::pi_v<float>));
}

namespace {
namespace log = LOGGER;
};  // namespace

BAKKESMOD_PLUGIN(
      RadialQuickchatWheel,
      "RadialQuickchatWheel",
      stringify(VERSION_MAJOR) "." stringify(VERSION_MINOR) "." stringify(VERSION_PATCH) "." stringify(VERSION_BUILD),
      /*UNUSED*/ NULL);

/**
 * @brief do the following when your plugin is loaded
 */
void RadialQuickchatWheel::onLoad() {
      // initialize things
      HookedEvents::gameWrapper = gameWrapper;

      // set up logging necessities
      log::set_cvarmanager(cvarManager);
      log::set_loglevel(log::LOGLEVEL::INFO);

      CVarManager::instance().set_cvar_prefix("rqw_");
      CVarManager::instance().set_cvarmanager(cvarManager);

      cvar_storage = std::make_unique<PersistentManagedCVarStorage>(this, "radialquickchatwheel_cvars", true, true);

      init_cvars();
      init_hooked_events();
}

/**
 * @brief group together the initialization of cvars
 */
void RadialQuickchatWheel::init_cvars() {
      CVarManager::instance().register_cvars();
      CVarManager::instance().get_cvar_enabled().addOnValueChanged([this](std::string oldValue, CVarWrapper newValue) {
            if (plugin_enabled && newValue.getBoolValue()) {
                  return;
            }
            plugin_enabled = newValue.getBoolValue();
            plugin_enabled ? enable_plugin() : disable_plugin();
      });
#define X(name, ...) cvar_storage->AddCVar(CVarManager::instance().get_cvar_prefix() + #name);
      LIST_OF_PLUGIN_CVARS
#undef X
}

/**
* @brief Group together the initialization of hooked events
*              that will exist over the lifetime of the plugin.
*/
void RadialQuickchatWheel::init_hooked_events() {
      HookedEvents::AddHookedEvent("Function Engine.GameInfo.PreExit", [this](std::string eventName) {
            // ASSURED CLEANUP
            onUnload();
      });
}

/**
* @brief Things that need to be set to be activated/run when the plugin is turned "on".
*/
void RadialQuickchatWheel::enable_plugin() {
      // hook events
      HookedEvents::AddHookedEventWithCaller<ActorWrapper>(
            "Function TAGame.GFxData_Chat_TA.UpdateChatGroups",
            [this](ActorWrapper notright, void * params, std::string eventName) {
                  b * dc = reinterpret_cast<b *>(notright.memory_address);
                  for (uint32_t i = 0; i < dc->a.c; ++i) {
                        c *          d = reinterpret_cast<c *>(dc->a.s + (sizeof(c) * i));
                        std::wstring e;
                        std::copy_n(reinterpret_cast<wchar_t *>(d->a.s), d->a.c - 1, std::back_inserter(e));
                        quickchats[i] = e;
                  }
            },
            true);
}

/**
* @brief Things that need to be deactivated when the plugin is turned "off".
*/
void RadialQuickchatWheel::disable_plugin() {
      // unhook events
}

/**
 * @brief This is for helping with IMGUI stuff
 *
 *  copied from: https://github.com/ocornut/imgui/discussions/3862
 *
 * @param width total width of items
 * @param alignment where on the line to align
 */
static inline void AlignForWidth(float width, float alignment = 0.5f) {
      float avail = ImGui::GetContentRegionAvail().x;
      float off   = (avail - width) * alignment;
      if (off > 0.0f) {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + off);
      }
}

/**
 * @brief https://mastodon.gamedev.place/@dougbinks/99009293355650878
 *
 * @param col_ The color the underline should be.
 */
static inline void AddUnderline(ImColor col_) {
      ImVec2 min = ImGui::GetItemRectMin();
      ImVec2 max = ImGui::GetItemRectMax();
      min.y      = max.y;
      ImGui::GetWindowDrawList()->AddLine(min, max, col_, 1.0f);
}

/**
 * @brief taken from https://gist.github.com/dougbinks/ef0962ef6ebe2cadae76c4e9f0586c69
 * "hyperlink urls"
 *
 * @param name_ The shown text.
 * @param URL_ The url accessed after clicking the shown text.
 * @param SameLineBefore_ Should use on the same line before?
 * @param SameLineAfter_ Should use on the same line after?
 */
static inline void TextURL(const char * name_, const char * URL_, uint8_t SameLineBefore_, uint8_t SameLineAfter_) {
      if (1 == SameLineBefore_) {
            ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
      }
      ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(0, 165, 255, 255));
      ImGui::Text("%s", name_);
      ImGui::PopStyleColor();
      if (ImGui::IsItemHovered()) {
            if (ImGui::IsMouseClicked(0)) {
                  // What if the URL length is greater than int but less than size_t?
                  // well then the program should crash, but this is fine.
                  const int nchar
                        = std::clamp(static_cast<int>(std::strlen(URL_)), 0, (std::numeric_limits<int>::max)() - 1);
                  wchar_t * URL = new wchar_t[nchar + 1];
                  wmemset(URL, 0, nchar + 1);
                  MultiByteToWideChar(CP_UTF8, 0, URL_, nchar, URL, nchar);
                  ShellExecuteW(NULL, L"open", URL, NULL, NULL, SW_SHOWNORMAL);

                  delete[] URL;
            }
            AddUnderline(ImGui::GetStyle().Colors[ImGuiCol_ButtonHovered]);
            ImGui::SetTooltip("  Open in browser\n%s", URL_);
      } else {
            AddUnderline(ImGui::GetStyle().Colors[ImGuiCol_Button]);
      }
      if (1 == SameLineAfter_) {
            ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
      }
}

/**
 * @brief This call usually includes ImGui code that is shown and rendered (repeatedly,
 * on every frame rendered) when your plugin is selected in the plugin
 * manager. AFAIK, if your plugin doesn't have an associated *.set file for its
 * settings, this will be used instead.
 *
 */
void RadialQuickchatWheel::RenderSettings() {
      // for imgui plugin window
      if (ImGui::Checkbox("Enable the plugin?", &plugin_enabled)) {
            CVarManager::instance().get_cvar_enabled().setValue(plugin_enabled);
      }

      if (ImGui::SliderFloat("SCALE", &m_scale, 0.5f, 5.0f)) {
      }

      if (ImGui::Checkbox("Lock the position", &m_lockPos)) {
            if (m_lockPos) {
                  m_windowFlags |= ImGuiWindowFlags_NoMove;
            } else {
                  m_windowFlags &= ~ImGuiWindowFlags_NoMove;
            }
      }
}

/**
 * @brief  "SetImGuiContext happens when the plugin's ImGui is initialized."
 * https://wiki.bakkesplugins.com/imgui/custom_fonts/
 *
 * also:
 * "Don't call this yourself, BM will call this function with a pointer
 * to the current ImGui context" -- pluginsettingswindow.h
 * ...
 *
 * @param ctx AFAIK The pointer to the ImGui context
 */
void RadialQuickchatWheel::SetImGuiContext(uintptr_t ctx) {
      ImGui::SetCurrentContext(reinterpret_cast<ImGuiContext *>(ctx));
}

/**
 * @brief Get the name of the plugin for the plugins tab in bakkesmod
 *
 *
 * @return The name of the plugin for the plugins tab in BakkesMod.
 */
std::string RadialQuickchatWheel::GetPluginName() {
      return "RadialQuickchatWheel";
}

/*
 * for when you've inherited from BakkesMod::Plugin::PluginWindow.
 * this lets  you do "togglemenu (GetMenuName())" in BakkesMod's console...
 * ie
 * if the following GetMenuName() returns "xyz", then you can refer to your
 * plugin's window in game through "togglemenu xyz"
 */

/**
 * @brief do the following on togglemenu open
 */
void RadialQuickchatWheel::OnOpen() {
      m_fWindowOpen = true;

      HookedEvents::AddHookedEvent("Function TAGame.PlayerActivityTracker_TA.HandleInput", [this](...) {
            // collect input
            // for some reason this gets called like, once a deliberate input has been made?
            // like, I'm unsure what really is the determining factor...
            // but since I'm kind of modeling this with the right stick in mind,
            // and it activates when the stick gets to the edge
            // I think it would work just fine
      });
      HookedEvents::AddHookedEventWithCaller<ActorWrapper>(
            "Function TAGame.PlayerActivityTracker_TA.HandleInputAxis",
            [this](ActorWrapper notright, void * params, std::string eventName) {
                  struct xyz {
                        unsigned char _[4];
                        int32_t       i;
                        unsigned char _2[4];
                        float         a;
                  } *         p   = reinterpret_cast<xyz *>(params);
                  std::string key = gameWrapper->GetFNameByIndex(p->i);
                  moves[key]      = p->a;
            });
      HookedEvents::AddHookedEvent(
            "Function TAGame.PlayerActivityTracker_TA.HandleInput",
            [this](...) {
                  // handle input segment

                  float y = moves["XboxTypeS_RightY"];
                  if (fabs(y + (1.f / 32768.f)) <= 1e-6) {
                        y = 0.f;
                  }
                  float x = moves["XboxTypeS_RightX"];
                  log::log_debug("sheeesh: x: {}, y: {}", x, y);
                  dir = CDIR::NONE;
                  if (fabs(y - x) <= 1e-6) {
                        dir = CDIR::NONE;
                  } else if (fabs(y) > fabs(x)) {
                        if (signbit(y)) {
                              // go down
                              dir = CDIR::DOWN;
                        } else if (y > 1e-6) {
                              // go up
                              dir = CDIR::UP;
                        }
                  } else {
                        if (signbit(x)) {
                              // go left
                              dir = CDIR::LEFT;
                        } else if (x > 1e-6) {
                              // go right
                              dir = CDIR::RIGHT;
                        }
                  }
            },
            true);
};

/**
 * @brief do the following on menu close
 */
void RadialQuickchatWheel::OnClose() {
      m_fWindowOpen = false;
      HookedEvents::RemoveHook("Function TAGame.PlayerActivityTracker_TA.HandleInputAxis");
      HookedEvents::RemoveHook("Function TAGame.PlayerActivityTracker_TA.HandleInput");
      HookedEvents::RemoveHook("Function TAGame.PlayerActivityTracker_TA.HandleInput");
      moves.clear();
};

/**
 * @brief (ImGui) Code called while rendering your menu window
 */
void RadialQuickchatWheel::Render() {
      ImGui::SetNextWindowBgAlpha(.3f);
      ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
      ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

      if (ImGui::Begin(GetMenuTitle().c_str(), &m_fWindowOpen, m_windowFlags)) {
            m_displaySize = ImGui::GetIO().DisplaySize;
            m_finalScale  = m_scale * m_displaySize.y / 1000;
            m_windowSize  = ImVec2(200.0f * m_finalScale, 200.0f * m_finalScale);
            m_radius      = m_windowSize.x * .5f;  // 100.0f * m_finalScale;
            //ImVec2 finalWindowPosition
            //      = m_windowPosition - ImVec2(50.0f * m_finalScale, 50.0f * m_finalScale) - m_windowSize / 4;
            ImGui::SetWindowSize(m_windowSize);
            ImGui::SetWindowFontScale(m_finalScale);
            // ImGui::SetWindowPos(finalWindowPosition);

            ImDrawList * drawList = ImGui::GetWindowDrawList();
            ImVec2       p        = ImGui::GetCursorScreenPos();

            ImVec2 stickCenter
                  = p
                    + ImVec2(
                          m_windowSize.x / 2,
                          m_windowSize.y
                                / 2);  // Because I need only square center position excluding outputs nums height

            drawList->AddCircleFilled(stickCenter, m_radius, col_white, 64);
            drawList->AddCircleFilled(stickCenter, 10, ImColor {0.f, 0.f, 1.f, 1.f}, 0);

            static std::vector<ImColor> kek3 {
                  ImColor {1.f, 0.f, 1.f, .5f},
                  ImColor {1.f, 1.f, 0.f, .5f},
                  ImColor {0.f, 1.f, 1.f, .5f},
                  ImColor {0.f, 0.f, 1.f, .5f},
            };

            static std::vector<ImColor> kek2 {
                  ImColor {1.f, 0.f, 0.f, 1.f},
                  ImColor {0.f, 1.f, 0.f, 1.f},
                  ImColor {0.f, 0.f, 1.f, 1.f},
                  ImColor {0.f, 1.f, 1.f, 1.f},
            };

            for (int i = 0, k = 45; i < 4; ++i, k -= 3) {
                  char buf2[256];
                  memset(buf2, 0, sizeof(buf2));
                  WideCharToMultiByte(
                        CP_UTF8,
                        0,
                        quickchats[i].c_str(),
                        static_cast<int>(quickchats[i].size()),
                        buf2,
                        256,
                        NULL,
                        NULL);

                  ImVec2 mpos  = ImGui::GetIO().MousePos - stickCenter;
                  ImVec2 mquad = mpos / ImVec2 {m_radius, m_radius};
                  int    knext = k + 90;
                  int    deg   = (to_degrees(atan2f(mquad.y, mquad.x)) + 180);
                  if ((i == static_cast<int>(dir))
                      || (deg <= knext && (deg >= k || (i == 3 && deg <= 45))
                          && sqrt(mpos.x * mpos.x + mpos.y * mpos.y) <= m_radius)) {
                        kek3[i] = ImColor {kek3[i].Value.x, kek3[i].Value.y, kek3[i].Value.z, 1.f};
                  } else {
                        kek3[i] = ImColor {kek3[i].Value.x, kek3[i].Value.y, kek3[i].Value.z, .5f};
                  }

                  ImVec2 wedge[32];
                  wedge[0] = stickCenter;
                  ImVec2 radvec {m_radius, m_radius};
                  for (int j = 1; j < 32; ++j, k += 3) {
                        wedge[j] = {stickCenter - (radvec * ImVec2 {cosf(to_radians(k)), sinf(to_radians(k))})};
                  }

                  drawList->AddConvexPolyFilled(wedge, 32, kek3[i]);  // for wedges

                  ImVec2              ts = ImGui::CalcTextSize(buf2);
                  std::vector<ImVec2> kek {
                        {                   -(ts.x * .5f), -.5f * m_radius - ts.y},
                        { (m_radius * .5f) - (ts.x * .5f),            -.5f * ts.y},
                        {                   -(ts.x * .5f),         .5f * m_radius},
                        {(-m_radius * .5f) - (ts.x * .5f),            -.5f * ts.y},
                  };
                  std::vector<ImVec2> kek5 {
                        {                   -(ts.x * .5f), -.5f * m_radius - ts.y},
                        {                (m_radius * .5f),            -.5f * ts.y},
                        {                   -(ts.x * .5f),         .5f * m_radius},
                        {(-m_radius * .5f) - (ts.x * .5f),            -.5f * ts.y},
                  };

                  drawList->AddText(stickCenter + kek[i], kek2[i], buf2);
                  drawList->AddCircleFilled(stickCenter + kek[i], 3, ImColor {0.f, 0.f, 0.f, 1.f});
                  drawList->AddCircleFilled(stickCenter + kek5[i], 3, ImColor {0.f, 0.f, 0.f, 1.f});
            }

            ImGui::PopStyleVar(2);
      }
      ImGui::End();
}

/**
 * @brief Returns the name of the menu to refer to it by
 *
 * @return The name used refered to by togglemenu
 */
std::string RadialQuickchatWheel::GetMenuName() {
      return "radialquickchatwheel";
};

/**
 * @brief Returns a std::string to show as the title
 *
 * @return The title of the menu
 */
std::string RadialQuickchatWheel::GetMenuTitle() {
      return "RadialQuickchatWheel";
};

/**
 * @brief Is it the active overlay(window)?
 *
 * @return True/False for being the active overlay
 */
bool RadialQuickchatWheel::IsActiveOverlay() {
      return true;
};

/**
 * @brief Should this block input from the rest of the program?
 * (aka RocketLeague and BakkesMod windows)
 *
 * @return True/False for if imgui should block input
 */
bool RadialQuickchatWheel::ShouldBlockInput() {
      return false;
};

/**
 * @brief Do the following when your plugin is unloaded
 *
 *  destroy things here, don't throw
 *  don't rely on this to assuredly run when RL is closed
 */
void RadialQuickchatWheel::onUnload() {
      HookedEvents::RemoveAllHooks();
}

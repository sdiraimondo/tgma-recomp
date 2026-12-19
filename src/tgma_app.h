// tgma - ReXGlue Recompiled Project
//
// Customize your app by overriding virtual hooks from rex::ReXApp.

#pragma once

#include <rex/cvar.h>
#include <rex/rex_app.h>
#include <rex/memory.h>
#include <rex/runtime.h>
#include <rex/ui/imgui_drawer.h>
#include <cstdio>
#include <filesystem>
#include <functional>

#include "tgma_translation.h"
#include "game_root_dialog.h"

class TgmaApp : public rex::ReXApp {
 public:
  using rex::ReXApp::ReXApp;

  static std::unique_ptr<rex::ui::WindowedApp> Create(
      rex::ui::WindowedAppContext& ctx) {
    return std::unique_ptr<TgmaApp>(new TgmaApp(ctx, "tgma",
        PPCImageConfig));
  }

  // Read game_root from config.ini (if --game_data_root was not already set on
  // the command line) so the user does not need to pass it every time.
  void OnConfigurePaths(rex::PathConfig& paths) override {
    rex::ReXApp::OnConfigurePaths(paths);
    if (paths.game_data_root.empty()) {
      const auto& game_root = tgma_translation::game_root();
      if (!game_root.empty()) {
        paths.game_data_root = game_root;
        REXLOG_INFO("[tgma] game_root from config.ini: {}", game_root.string());
      }
    }
  }

  // If no game data root is known (no CLI arg, no config.ini), show an ImGui
  // folder picker dialog and wait for the user to pick one asynchronously.
  std::optional<rex::PathConfig> OnFinalizePaths(
      const rex::PathConfig& defaults,
      std::function<void(rex::PathConfig)> resume) override {
    if (!defaults.game_data_root.empty())
      return defaults;

    // Store the resume callback and show the folder picker.
    game_root_resume_ = std::move(resume);

    if (auto* drawer = imgui_drawer()) {
      auto* dialog = new tgma::GameRootDialog(
          drawer, [this](std::string chosen) {
            rex::PathConfig paths;
            paths.game_data_root = chosen;
            // Keep other fields empty; the resume callback will fill in what
            // ConstructRuntime needs (it only requires game_data_root to be
            // non-empty and a valid directory).
            if (game_root_resume_) {
              auto cb = std::move(game_root_resume_);
              game_root_resume_ = nullptr;
              cb(std::move(paths));
            }
          });
      drawer->AddDialog(dialog);
      waiting_for_game_root_ = true;
    } else {
      REXLOG_ERROR("[tgma] cannot show game root picker: no ImGui drawer");
    }

    return std::nullopt;  // async: wait for the user to pick a folder
  }

  void OnPostLoadXexImage() override {
    // Load the user configuration (config.ini: language = eng | jap) and,
    // when English is selected, patch the guest image strings loaded from
    // default.xex right after LoadXexImage() and before the guest module
    // launches. This preserves the v1.0.0 Japanese behaviour by default.
    tgma_translation::load_translation_config();
    if (tgma_translation::translation_enabled()) {
      tgma_translation::apply_english_translation(runtime()->memory());
    }
  }

  // Override virtual hooks for customization:
  // void OnPostInitLogging() override {}
  // void OnLoadXexImage(std::string& xex_image) override {}
  // void OnPostLoadXexImage() override {}
  // void OnPostSetup() override {}
  // void OnCreateDialogs(rex::ui::ImGuiDrawer* drawer) override {}
  // std::unique_ptr<rex::ui::ImGuiDialog> CreateAchievementsOverlay() override;
  // std::unique_ptr<rex::ui::AchievementNotificationDialog>
  // CreateAchievementNotificationDialog() override;
  // void OnShutdown() override {}
  // void OnConfigurePaths(rex::PathConfig& paths) override {}

  // TGM Ace needs the Xenos GPU emulation plugin: default to 'xenos' unless
  // the gpu_plugin cvar says otherwise (empty = no GPU emulation = black
  // screen, the game then spams guest access violations).
  void OnPreSetup(rex::RuntimeConfig& config) override {
    rex::ReXApp::OnPreSetup(config);
    if (config.gpu_plugin.empty())
      config.gpu_plugin = "xenos";

    // TGM Ace: activer l'émulation clavier/souris et définir des contrôles
    // clavier par défaut optimisés (SetFlagByName passe par le registre par
    // nom de chaîne, plus sûr que REXCVAR_SET à l'initialisation statique).
    rex::cvar::SetFlagByName("mnk_mode", "true");
    rex::cvar::SetFlagByName("keybind_start", "Return");
    rex::cvar::SetFlagByName("keybind_back", "Escape");
    rex::cvar::SetFlagByName("keybind_a", "Space");
    rex::cvar::SetFlagByName("keybind_b", "Backspace");
    rex::cvar::SetFlagByName("keybind_x", "X");
    rex::cvar::SetFlagByName("keybind_y", "C");
    rex::cvar::SetFlagByName("keybind_left_shoulder", "Q");
    rex::cvar::SetFlagByName("keybind_right_shoulder", "W");
    rex::cvar::SetFlagByName("keybind_left_trigger", "A");
    rex::cvar::SetFlagByName("keybind_right_trigger", "S");
    rex::cvar::SetFlagByName("keybind_lstick_press", "F");
    rex::cvar::SetFlagByName("keybind_rstick_press", "K");
    rex::cvar::SetFlagByName("keybind_lstick_up", "Up");
    rex::cvar::SetFlagByName("keybind_lstick_down", "Down");
    rex::cvar::SetFlagByName("keybind_lstick_left", "Left");
    rex::cvar::SetFlagByName("keybind_lstick_right", "Right");
    rex::cvar::SetFlagByName("keybind_rstick_up", "I");
    rex::cvar::SetFlagByName("keybind_rstick_down", "K");
    rex::cvar::SetFlagByName("keybind_rstick_left", "J");
    rex::cvar::SetFlagByName("keybind_rstick_right", "L");
    rex::cvar::SetFlagByName("keybind_dpad_up", "Shift+Up");
    rex::cvar::SetFlagByName("keybind_dpad_down", "Shift+Down");
    rex::cvar::SetFlagByName("keybind_dpad_left", "Shift+Left");
    rex::cvar::SetFlagByName("keybind_dpad_right", "Shift+Right");
    rex::cvar::SetFlagByName("keybind_guide", "");
  }

 private:
  std::function<void(rex::PathConfig)> game_root_resume_;
  bool waiting_for_game_root_ = false;
};

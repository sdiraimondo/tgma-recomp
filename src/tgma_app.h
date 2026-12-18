// tgma - ReXGlue Recompiled Project
//
// Customize your app by overriding virtual hooks from rex::ReXApp.

#pragma once

#include <rex/rex_app.h>

class TgmaApp : public rex::ReXApp {
 public:
  using rex::ReXApp::ReXApp;

  static std::unique_ptr<rex::ui::WindowedApp> Create(
      rex::ui::WindowedAppContext& ctx) {
    return std::unique_ptr<TgmaApp>(new TgmaApp(ctx, "tgma",
        PPCImageConfig));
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
  }
};

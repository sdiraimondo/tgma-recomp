// game_root_dialog.h
//
// ImGui dialog prompting the user to select the TGM Ace game data folder
// (the one containing default.xex) at first launch when no game_root is
// configured. Derived from rex::ui::ImGuiDialog.

#pragma once

#include <functional>
#include <string>

#include <rex/ui/imgui_dialog.h>

namespace tgma {

// Dialog prompting the user to pick the game data folder.
// on_picked is invoked with the chosen folder once the user confirms.
class GameRootDialog : public rex::ui::ImGuiDialog {
 public:
  using OnPicked = std::function<void(std::string)>;

  GameRootDialog(rex::ui::ImGuiDrawer* drawer, OnPicked on_picked);
  ~GameRootDialog() override = default;

 protected:
  void OnShow() override;
  void OnDraw(ImGuiIO& io) override;

 private:
  OnPicked on_picked_;
  std::string current_path_;
  std::string status_;
  bool scanning_ = false;

  void RefreshEntries();
  bool IsGameRoot(const std::filesystem::path& p) const;
  void EnterDirectory(const std::filesystem::path& p);
};

}  // namespace tgma

// game_root_dialog.cpp
//
// Folder picker dialog for the TGM Ace game data root.

#include "game_root_dialog.h"

#include <imgui.h>

#include <rex/filesystem.h>
#include <rex/logging.h>

#include <algorithm>
#include <filesystem>
#include <string>

namespace tgma {
namespace {

std::string FolderName(const std::filesystem::path& p) {
    if (p.has_filename() && !p.filename().empty())
        return p.filename().string();
    return p.string();
}

}  // namespace

GameRootDialog::GameRootDialog(rex::ui::ImGuiDrawer* drawer, OnPicked on_picked)
    : rex::ui::ImGuiDialog(drawer), on_picked_(std::move(on_picked)) {
    // Start from the executable's folder (likely next to game_data).
    current_path_ = rex::filesystem::GetExecutableFolder().string();
    if (current_path_.empty())
        current_path_ = std::filesystem::current_path().string();
    RefreshEntries();
}

void GameRootDialog::OnShow() {
    status_.clear();
    scanning_ = false;
}

void GameRootDialog::RefreshEntries() {
    // Nothing to cache; entries are enumerated directly in OnDraw.
}

bool GameRootDialog::IsGameRoot(const std::filesystem::path& p) const {
    std::error_code ec;
    return std::filesystem::is_regular_file(p / "default.xex", ec);
}

void GameRootDialog::EnterDirectory(const std::filesystem::path& p) {
    std::error_code ec;
    if (!std::filesystem::is_directory(p, ec)) return;
    current_path_ = p.lexically_normal().string();
    status_.clear();
}

void GameRootDialog::OnDraw(ImGuiIO& io) {
    (void)io;

    ImGui::SetNextWindowSize(ImVec2(700, 500), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Sélectionner le dossier du jeu TGM Ace", nullptr,
                      ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }

    ImGui::TextWrapped(
        "Choisissez le dossier contenant le fichier default.xex (votre copie du jeu).\n"
        "Les données du jeu (XEX/assets) ne sont pas incluses dans ce portage.");

    ImGui::Separator();

    // Path input.
    static char path_buf[1024] = {};
    if (current_path_.size() < sizeof(path_buf) - 1) {
        std::strncpy(path_buf, current_path_.c_str(), sizeof(path_buf) - 1);
        path_buf[sizeof(path_buf) - 1] = '\0';
    } else {
        path_buf[sizeof(path_buf) - 1] = '\0';
    }
    if (ImGui::InputText("##game_root_path", path_buf, sizeof(path_buf),
                         ImGuiInputTextFlags_EnterReturnsTrue)) {
        current_path_ = path_buf;
    }
    ImGui::SameLine();
    if (ImGui::Button("Valider le chemin")) {
        current_path_ = path_buf;
        if (IsGameRoot(current_path_)) {
            if (on_picked_) on_picked_(current_path_);
            Close();
        } else {
            status_ = "Ce dossier ne contient pas de default.xex.";
        }
    }

    ImGui::Separator();

    // Current path display + up button.
    ImGui::Text("Dossier courant :");
    ImGui::SameLine();
    ImGui::TextWrapped("%s", current_path_.c_str());
    ImGui::SameLine();
    if (ImGui::Button("..")) {
        EnterDirectory(std::filesystem::path(current_path_).parent_path());
    }

    ImGui::Separator();

    // Directory listing.
    ImGui::BeginChild("folder_list", ImVec2(0, 300), true);
    std::error_code ec;
    if (!std::filesystem::exists(current_path_, ec)) {
        ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "Chemin introuvable.");
    } else {
        // ".." entry (except at root).
        std::filesystem::path parent = std::filesystem::path(current_path_).parent_path();
        if (parent != current_path_) {
            if (ImGui::Selectable("[..]  .. (parent directory)", false,
                                  ImGuiSelectableFlags_AllowDoubleClick)) {
                EnterDirectory(parent);
            }
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                EnterDirectory(parent);
        }

        // Collect sub-directories.
        std::vector<std::filesystem::path> dirs;
        for (const auto& entry : std::filesystem::directory_iterator(current_path_, ec)) {
            if (entry.is_directory()) {
                dirs.push_back(entry.path());
            }
        }
        std::sort(dirs.begin(), dirs.end());

        for (const auto& d : dirs) {
            std::string label = "[D]  " + FolderName(d);
            bool selected = false;
            if (ImGui::Selectable(label.c_str(), selected,
                                  ImGuiSelectableFlags_AllowDoubleClick)) {
                EnterDirectory(d);
            }
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                EnterDirectory(d);
        }

        if (dirs.empty()) {
            ImGui::Text("(aucun sous-dossier)");
        }
    }
    ImGui::EndChild();

    ImGui::Separator();

    // Status message.
    if (!status_.empty()) {
        ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "%s", status_.c_str());
    }

    // Is current path a valid game root?
    bool valid = IsGameRoot(current_path_);
    ImGui::Text("%s", valid ? "✔ default.xex trouvé dans ce dossier."
                            : "✖ default.xex introuvable dans ce dossier.");

    ImGui::Separator();

    // Action buttons.
    if (ImGui::Button("Annuler", ImVec2(100, 0))) {
        Close();
    }
    ImGui::SameLine();
    if (ImGui::Button("Sélectionner ce dossier", ImVec2(200, 0))) {
        if (valid && on_picked_) {
            on_picked_(current_path_);
            Close();
        } else if (!valid) {
            status_ = "Veuillez choisir un dossier contenant default.xex.";
        }
    }

    ImGui::End();
}

}  // namespace tgma

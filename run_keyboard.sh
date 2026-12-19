#!/usr/bin/env bash
# Lance TGM Ace (portage ReXGlue) avec les contrôles clavier activés.
#
# Pré-requis :
#   - SDK ReXGlue buildé dans /tmp/opencode/rexglue-sdk
#   - projet buildé (build/tgma) avec le plugin GPU staged à côté
#   - un serveur X (DISPLAY) ou Xvfb (:99)
#   - un périphérique audio joignable (pipewire/pulse) sinon violations guest
#
# Contrôles clavier (mnk_mode=true) :
#   Entrée         : Start      (démarrer la partie / valider)
#   Échap          : Back       (annuler / retourner au menu)
#   Espace         : A          (valider / tourner la pièce)
#   Retour arrière : B          (annuler)
#   X / C          : X / Y
#   Q / W          : Épaule gauche / droite
#   A / S          : Gâchette gauche / droite
#   F / K          : Stick gauche / droit pressé
#   Flèches        : Déplacement (stick gauche)
#   I/K/J/L        : Stick droit
#   Shift+Flèches  : D-pad
#
# Usage : ./run_keyboard.sh [--vulkan_device N] [autres options du jeu]
set -euo pipefail
cd "$(dirname "$0")"

export LD_LIBRARY_PATH="/tmp/opencode/rexglue-sdk/out/linux-amd64:/tmp/opencode/devprefix/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"

GAME_ROOT="${GAME_ROOT:-/home/stephane/Dev/tgma-recomp/private/iso_extract}"

# Nettoie les segments shm orphelins du SDK (cause des SIGBUS) s'il n'y a
# pas d'instance en cours.
if ! ps -C tgma -o stat= 2>/dev/null | grep -qv '^Z'; then
  rm -f /dev/shm/xenia_memory_* 2>/dev/null || true
fi

# gpu_plugin=xenos est le défaut de l'app (TgmaApp::OnPreSetup).
# mnk_mode=true active l'émulation clavier/souris.
# Les keybinds sont passés en ligne de commande (le fichier config/controls.toml
# est une référence ; le chargement automatique du TOML dépend du chemin
# config_path du SDK qui n'est pas garanti).
#
# PAS de --keybind_guide="" ici : le défaut SDK est déjà vide, et un flag CLI11
# à valeur vide (--opt=) avale l'argument suivant — --game_data_root serait
# consommé silencieusement (allow_extras) et le jeu refuserait de démarrer.
exec ./build/tgma \
  --mnk_mode=true \
  --keybind_start="Return" \
  --keybind_back="Escape" \
  --keybind_a="Space" \
  --keybind_b="Backspace" \
  --keybind_x="X" \
  --keybind_y="C" \
  --keybind_left_shoulder="Q" \
  --keybind_right_shoulder="W" \
  --keybind_left_trigger="A" \
  --keybind_right_trigger="S" \
  --keybind_lstick_press="F" \
  --keybind_rstick_press="K" \
  --keybind_lstick_up="Up" \
  --keybind_lstick_down="Down" \
  --keybind_lstick_left="Left" \
  --keybind_lstick_right="Right" \
  --keybind_rstick_up="I" \
  --keybind_rstick_down="K" \
  --keybind_rstick_left="J" \
  --keybind_rstick_right="L" \
  --keybind_dpad_up="Shift+Up" \
  --keybind_dpad_down="Shift+Down" \
  --keybind_dpad_left="Shift+Left" \
  --keybind_dpad_right="Shift+Right" \
  --game_data_root "$GAME_ROOT" \
  "$@"

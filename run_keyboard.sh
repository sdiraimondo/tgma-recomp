#!/usr/bin/env bash
# Lance TGM Ace (portage ReXGlue) avec les contrôles clavier activés.
#
# Fonctionne :
#   - depuis le dépôt (binary build/tgma, libs SDK locale /tmp/opencode/...)
#   - depuis un paquet autonome (tgma, librexruntime.so et
#     librexgpu-xenos.so à côté de ce script, ex. dist/tgma-v1.0.0-linux-amd64)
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
# Données du jeu (non incluses) : définir GAME_ROOT ou placer les données
# dans game_data/ à côté du script.
#
# Usage : ./run_keyboard.sh [--vulkan_device N] [autres options du jeu]
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"

# Libs : paquet autonome si présent, sinon SDK/toolchain de dev.
if [ -f "$HERE/librexruntime.so" ] && [ -f "$HERE/librexgpu-xenos.so" ]; then
  LIB_DIRS="$HERE"
  BIN="$HERE/tgma"
else
  LIB_DIRS="/tmp/opencode/rexglue-sdk/out/linux-amd64:/tmp/opencode/devprefix/usr/lib/x86_64-linux-gnu"
  BIN="$HERE/build/tgma"
fi
export LD_LIBRARY_PATH="$LIB_DIRS${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

if [ ! -x "$BIN" ]; then
  echo "Erreur : binaire introuvable : $BIN" >&2
  exit 1
fi

# Racine des données du jeu : $GAME_ROOT, game_data/ local, ou arborescence dev.
if [ -z "${GAME_ROOT:-}" ]; then
  for _c in \
      "$HERE/game_data" \
      "$HERE/../tgma-recomp/private/iso_extract" \
      "$HERE/../../tgma-recomp/private/iso_extract" \
      "$HERE/../../../tgma-recomp/private/iso_extract" \
      "/home/stephane/Dev/tgma-recomp/private/iso_extract"; do
    if [ -f "$_c/default.xex" ]; then GAME_ROOT="$_c"; break; fi
  done
fi
GAME_ROOT="${GAME_ROOT:-/home/stephane/Dev/tgma-recomp/private/iso_extract}"
if [ ! -f "$GAME_ROOT/default.xex" ]; then
  echo "Erreur : données du jeu introuvables dans '$GAME_ROOT' (définir GAME_ROOT)." >&2
  exit 1
fi

# Nettoie les segments shm orphelins du SDK (cause des SIGBUS) s'il n'y a
# pas d'instance vivante (les processus zombies sont ignorés).
if ! ps -C tgma -o stat= 2>/dev/null | grep -qv '^Z'; then
  rm -f /dev/shm/xenia_memory_* 2>/dev/null || true
fi

# gpu_plugin=xenos est le défaut de l'app (TgmaApp::OnPreSetup).
# mnk_mode=true active l'émulation clavier/souris.
# Les keybinds sont passés en ligne de commande (config/controls.toml est une
# référence). PAS de --keybind_guide="" : un flag CLI11 à valeur vide avale
# l'argument suivant (--game_data_root serait consommé silencieusement).
exec "$BIN" \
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

#!/usr/bin/env bash
# Lance TGM Ace (portage ReXGlue) avec les contrôles clavier (mnk_mode).
#
# Pré-requis :
#   - SDK ReXGlue buildé dans /tmp/opencode/rexglue-sdk
#   - projet buildé (build/tgma) avec le plugin GPU staged à côté
#   - un serveur X (DISPLAY) ou Xvfb (:99)
#   - un périphérique audio joignable (pipewire/pulse) sinon violations guest
#
# Contrôles clavier (mnk_mode=true, keybinds par défaut du SDK) :
#   Entrée         : Start (démarrer la partie)
#   Espace / ;     : A (valider / tourner pièce)
#   Z / Tab        : Back (annuler / retourner au menu)
#   X              : X button
#   W/A/S/D        : Left stick (déplacer pièce)
#   Flèches        : Right stick (souris si mnk_mouse=true)
#   Shift+Flèches  : D-pad
#   1 / 3          : Left / Right shoulder
#   Q,I / E,O      : Left / Right trigger
#   F / K          : Left / Right stick press
#
# Usage : ./run_mnk.sh [--vulkan_device N]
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
exec ./build/tgma --mnk_mode=true --game_data_root "$GAME_ROOT" "$@"

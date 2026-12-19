#!/usr/bin/env bash
# Lance TGM Ace (portage ReXGlue) avec la configuration de travail connue.
#
# Pré-requis :
#   - SDK ReXGlue buildé dans /tmp/opencode/rexglue-sdk
#   - projet buildé (build/tgma) avec le plugin GPU staged à côté
#   - un serveur X (DISPLAY) ou Xvfb (:99 via /tmp/opencode/devprefix/usr/bin/Xvfb)
#   - un périphérique audio (pipewire/pulse) — sinon le jeu boucle sur des
#     violations d'accès guest (read 0x14) et ne rend pas.
#
# Usage : ./run.sh [--vulkan_device N]
set -euo pipefail
cd "$(dirname "$0")"

export LD_LIBRARY_PATH="/tmp/opencode/rexglue-sdk/out/linux-amd64:/tmp/opencode/devprefix/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"

GAME_ROOT="${GAME_ROOT:-/home/stephane/Dev/tgma-recomp/private/iso_extract}"

# Le SDK mappe la memoire guest via shm_open (/dev/shm/xenia_memory_*) et ne
# fait pas le unlink sur crash/kill : des segments orphelins finissent par
# remplir /dev/shm (3.9 Go) et les lancements suivants meurent en SIGBUS.
# On ne nettoie que si aucune instance ne tourne.
if ! ps -C tgma -o stat= 2>/dev/null | grep -qv '^Z'; then
  rm -f /dev/shm/xenia_memory_* 2>/dev/null || true
fi

# gpu_plugin=xenos est déjà le défaut de l'app (TgmaApp::OnPreSetup) ;
# --game_data_root est requis (racine des assets du jeu).
exec ./build/tgma --game_data_root "$GAME_ROOT" "$@"
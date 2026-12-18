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

# gpu_plugin=xenos est déjà le défaut de l'app (TgmaApp::OnPreSetup) ;
# --game_data_root est requis (racine des assets du jeu).
exec ./build/tgma --game_data_root "$GAME_ROOT" "$@"
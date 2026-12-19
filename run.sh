#!/usr/bin/env bash
# Lance TGM Ace (portage ReXGlue) avec la configuration par défaut.
#
# Fonctionne depuis le dépôt (build/tgma) ou un paquet autonome (tgma et libs
# à côté du script). Données du jeu : $GAME_ROOT ou game_data/ local.
#
# Usage : ./run.sh [--vulkan_device N] [autres options du jeu]
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"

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

# Le SDK mappe la mémoire guest via shm_open (/dev/shm/xenia_memory_*) et ne
# fait pas le unlink sur crash/kill : des segments orphelins finissent par
# remplir /dev/shm et les lancements suivants meurent en SIGBUS. On ne nettoie
# que si aucune instance tgma vivante ne tourne (zombies ignorés).
if ! ps -C tgma -o stat= 2>/dev/null | grep -qv '^Z'; then
  rm -f /dev/shm/xenia_memory_* 2>/dev/null || true
fi

# gpu_plugin=xenos est déjà le défaut de l'app (TgmaApp::OnPreSetup).
exec "$BIN" --game_data_root "$GAME_ROOT" "$@"

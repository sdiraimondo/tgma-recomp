#!/usr/bin/env bash
# Construit le paquet binaire autonome de TGM Ace (ReXGlue) pour Linux amd64.
#
# Contenu : tgma, librexruntime.so, librexgpu-xenos.so, lanceurs (run*.sh),
# controls.toml, README.md, version.txt, SHA256SUMS + archive .tar.gz.
# Les données du jeu (XEX/assets propriétaires) ne sont pas incluses.
#
# Usage : ./make_release.sh [version]   (défaut : v1.1)
set -euo pipefail
cd "$(dirname "$0")"

VERSION="${1:-v1.1}"
SDK_DIR="${SDK_DIR:-/tmp/opencode/rexglue-sdk}"
SDK_OUT="${SDK_OUT:-$SDK_DIR/out/linux-amd64}"
NAME="tgma-${VERSION}-linux-amd64"
PKG="dist/${NAME}"

for f in build/tgma build/librexgpu-xenos.so "$SDK_OUT/librexruntime.so"; do
  if [ ! -f "$f" ]; then
    echo "Erreur : $f manquant (rebuild d'abord)." >&2
    exit 1
  fi
done

rm -rf "$PKG" "dist/${NAME}.tar.gz" "dist/${NAME}.tar.gz.sha256"
mkdir -p "$PKG"

cp build/tgma "$PKG/tgma"
cp "$SDK_OUT/librexruntime.so" "$PKG/librexruntime.so"
cp build/librexgpu-xenos.so "$PKG/librexgpu-xenos.so"
cp run.sh run_mnk.sh run_keyboard.sh "$PKG/"
cp config/controls.toml "$PKG/controls.toml"
cp config.ini "$PKG/config.ini"
cp README.md "$PKG/README.md"
chmod +x "$PKG/tgma" "$PKG/run.sh" "$PKG/run_mnk.sh" "$PKG/run_keyboard.sh"

# SDL3 charge dynamiquement les bibliothèques X11 et audio (pipewire/pulse)
# par leur nom non versionné (libX11.so, libXcursor.so, libpipewire-0.3.so,
# libpulse.so, ...), fourni uniquement par les paquets -dev. On embarque les
# .so réels + liens non versionnés pour un paquet autonome.
# Sans pipewire/pulse, l'audio échoue -> violations guest read 0x14 et le jeu
# ne rend pas.
DEV_PREFIX="${DEV_PREFIX:-/tmp/opencode/devprefix}"
DLOPEN_LIBS="libX11.so libXcursor.so libXext.so libXfixes.so libXi.so libXrandr.so libXss.so libXtst.so libpipewire-0.3.so libpulse.so"
for lib in $DLOPEN_LIBS; do
  src="$DEV_PREFIX/usr/lib/x86_64-linux-gnu/$lib"
  if [ ! -e "$src" ]; then
    echo "Erreur : $src manquant (paquet X11 -dev requis pour le bundle)." >&2
    exit 1
  fi
  real="$(readlink -f "$src")"
  base="$(basename "$real")"
  cp "$real" "$PKG/$base"
  ln -s "$base" "$PKG/$lib"
done

cat > "$PKG/version.txt" <<EOF
version=$VERSION
date=$(date -u +%Y-%m-%dT%H:%M:%SZ)
project_commit=$(git rev-parse HEAD 2>/dev/null || echo unknown)
sdk_commit=$(git -C "$SDK_DIR" rev-parse HEAD 2>/dev/null || echo unknown)
EOF

# Vérifie que les dépendances se résolvent avec seules les libs du paquet
# (hors bibliothèques système standard).
for bin in "$PKG/tgma" "$PKG/librexruntime.so" "$PKG/librexgpu-xenos.so"; do
  if LD_LIBRARY_PATH="$PKG" ldd "$bin" | grep -q "not found"; then
    echo "Erreur : dépendance non résolue pour $bin :" >&2
    LD_LIBRARY_PATH="$PKG" ldd "$bin" | grep "not found" >&2
    exit 1
  fi
done

(
  cd "$PKG"
  sha256sum tgma librexruntime.so librexgpu-xenos.so lib*.so.* run.sh run_mnk.sh \
    run_keyboard.sh controls.toml config.ini README.md version.txt > SHA256SUMS
)
tar -C dist -czf "dist/${NAME}.tar.gz" "$NAME"
(
  cd dist
  sha256sum "${NAME}.tar.gz" > "${NAME}.tar.gz.sha256"
)

echo "Paquet prêt : dist/${NAME}/"
cat "dist/${NAME}.tar.gz.sha256"

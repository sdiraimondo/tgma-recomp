# Portage ReXGlue de Tetris the Grand Master Ace (Xbox 360 → PC/Linux)

Portage du jeu vers le **SDK ReXGlue** (recompilation PPC→C++ + émulation GPU
Xbox 360 via Vulkan), approach validée après une première tentative avec un
runtime maison (projet frère `tgma-recomp`, conservé comme référence).

## État au 2026-12-18

- ✅ Codegen : `default.xex` (Title ID 434107D2) recompilé en ~105 fichiers C++
  (`rexglue codegen tgma_manifest.toml`, ~46 s).
- ✅ Build : binaire `build/tgma` (CMake + clang 18, SDK en `add_subdirectory`).
- ✅ Lancement : fenêtre SDL/X11, plugin GPU `librexgpu-xenos.so` staged,
  Vulkan (Intel HD 520 / llvmpipe).
- ✅ **Rendu** : le jeu présente des frames 1280x720 (~40-60 i/s, logs
  `XELOG_GPU PRESENT`) pendant ~20 s après le démarrage.
- ❌ Crash après ~20 s de rendu (SIGSEGV dans l'init audio du jeu, global
  « périphérique audio courant » remis à 0 puis déséreferencé — analyse en
  cours, voir plus bas).

## Lancement

```sh
export LD_LIBRARY_PATH=/tmp/opencode/rexglue-sdk/out/linux-amd64:/tmp/opencode/devprefix/usr/lib/x86_64-linux-gnu:$LD_LIBRARY_PATH
./build/tgma --gpu_plugin xenos --game_data_root /home/stephane/Dev/tgma-recomp/private/iso_extract
```

Notes :

- `--gpu_plugin xenos` est **requis** (cvar vide = pas d'émulation GPU, écran noir).
- Les logs écrits dans `build/logs/tgma_NNN.log` (niveaux : `--log_level debug`).
- Si aucun périphérique audio n'est disponible, le jeu spamme des violations
  d'accès guest (`read of guest 0x14`) : un périphérique de lecture doit exister
  (SDL3 init audio).

## Build (sans sudo, toolchain locale)

```sh
export LD_LIBRARY_PATH=/home/stephane/local/usr/lib/x86_64-linux-gnu:$LD_LIBRARY_PATH
export CMAKE_ROOT=/home/stephane/local/usr/share/cmake
export PKG_CONFIG_PATH=/tmp/opencode/devprefix/usr/lib/x86_64-linux-gnu/pkgconfig:/tmp/opencode/devprefix/usr/share/pkgconfig
export REXGLUE_DEV_PREFIX=/tmp/opencode/devprefix
LP=/tmp/opencode/devprefix/usr/lib/x86_64-linux-gnu
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_C_FLAGS="-march=x86-64-v2" -DCMAKE_CXX_FLAGS="-march=x86-64-v2" \
  -DCMAKE_SHARED_LINKER_FLAGS="-L$LP" -DCMAKE_EXE_LINKER_FLAGS="-L$LP" \
  -DREXSDK_DIR=/tmp/opencode/rexglue-sdk \
  -DCMAKE_PREFIX_PATH="/tmp/opencode/devprefix;/tmp/opencode/vulkan-sdk"
cmake --build build -j"$(nproc)"
```

Le SDK ReXGlue (v0.10.0, `/tmp/opencode/rexglue-sdk`) porte deux correctifs
locaux pour builder sans sudo avec clang 18 :

1. `CMakeLists.txt` : `add_compile_definitions(__cpp_concepts=202002L)` après
   `thirdparty` (clang 18 annonce 201907 ; l'en-tête libstdc++ `<expected>`
   exige ≥ 202002L).
2. `src/graphics/CMakeLists.txt` : includes Wayland/XCB du préfixe de dev
   (`REXGLUE_DEV_PREFIX`) pour `rexgpu-xenos`.

## Fonctions manquantes (`config/functions.toml`)

La découverte automatique du codegen manque des cibles d'appels indirects
(stubs d'imports, tables de pointeurs). 64 entrées au total :

- 2 cibles de branches statiques (`0x820E2C40`, `0x8215DBF8`) — exigées par la
  validation du codegen.
- 62 cibles trouvées en scannant les **sections de données** de l'image guest
  dumpée à l'exécution (pointeurs u32 BE vers `.text`, hors fonctions connues,
  précédés d'une frontière `blr`/`nop`/zero/`b`). Script : voir
  `tgma-recomp/docs/NOTES.md`. Sans ces entrées le jeu meurt sur
  `InvalidFunctionTrap` (ex. `0x8233AFF8`) ou spammedes violations d'accès.

## Crash audio restant (analyse en cours)

- SIGSEGV déterministe sous gdb : `sub_820E5E08` (tgma_recomp.20.cpp) lit le
  global `0x823DB0A0` (« périphérique audio courant ») à 0 et déséférence +20.
- Watchpoint matériel : le global alterne register (`sub_820DB780`) /
  unregister (`sub_820DB100`, met 0) 3 fois pendant l'init, dernière écriture
  = 0, puis crash ~20 s plus tard (pendant le rendu, chaînes de pipelines
  neuves → transition d'écran/music title theme probable).
- Périphérique hôte : « System audio playback device » 6 canaux 48 kHz (le jeu
  attend sans doute une topologie stéréo ; le SDK downmix côté hôte).
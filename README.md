# Portage ReXGlue de Tetris the Grand Master Ace (Xbox 360 → PC/Linux)

Portage du jeu vers le **SDK ReXGlue** (recompilation PPC→C++ + émulation GPU
Xbox 360 via Vulkan), approche validée après une première tentative avec un
runtime maison (projet frère `tgma-recomp`, conservé comme référence).

## État au 2026-12-18

- ✅ Codegen : `default.xex` (Title ID 434107D2) recompilé en ~105 fichiers C++
  (`rexglue codegen tgma_manifest.toml`, ~46 s).
- ✅ Build : binaire `build/tgma` (CMake + clang 18, SDK en `add_subdirectory`).
- ✅ Lancement : fenêtre SDL/X11, plugin GPU `librexgpu-xenos.so` staged,
  Vulkan (Intel HD 520 / llvmpipe).
- ✅ **Rendu** : le jeu présente des frames 1280x720 (~40-60 i/s, logs
  `XELOG_GPU PRESENT`) pendant ~20 s après le démarrage. Vérifié aussi sous
  Xvfb :99 + llvmpipe (193 PRESENT/15 s, 0 violation).
- ✅ Audio : SDL3 rebuildé avec pipewire+pulseaudio (en-têtes/libs dev dans
  `/tmp/opencode/devprefix`, via `PKG_CONFIG_PATH`) ; auparavant seul le
  driver *dummy* était compilé et `SDL_InitSubSystem(SDL_INIT_AUDIO)`
  échouait → bourbier de violations guest `read 0x14`.
- ❌ Crash restant : le jeu meurt après ~20 s de rendu (SIGSEGV/SIGFPE/SIGBUS
  selon la pression mémoire) dans l'init/moteur audio du jeu — analyse plus
  bas et dans `tgma-recomp/docs/NOTES.md`.
- ⚠️ **Pression mémoire** : la machine (7.7 Go RAM, swap Nearly full) est
  juste pour le jeu + le SDK (arène guest + tampon vidéo 512 Mo commités).
  En pénurie, `Memory::Initialize` meurt en SIGBUS et les crashs changent de
  place. Fermer le navigateur etc. avant de jouer.

## Lancement

```sh
./run.sh                      # ou :
export LD_LIBRARY_PATH=/tmp/opencode/rexglue-sdk/out/linux-amd64:/tmp/opencode/devprefix/usr/lib/x86_64-linux-gnu:$LD_LIBRARY_PATH
./build/tgma --game_data_root /home/stephane/Dev/tgma-recomp/private/iso_extract
```

Notes :

- `gpu_plugin` vaut `xenos` par défaut (mis dans `TgmaApp::OnPreSetup`) ;
  sans émulation GPU : écran noir + bourbier de violations.
- Un **périphérique audio doit être joignable** (pipewire/pulse via les
  sockets dans `/run/user/$UID`) : sinon le jeu spamme `read of guest 0x14`
  et ne rend jamais.
- Les logs écrits dans `build/logs/tgma_NNN.log` (niveaux : `--log_level debug` ;
  les lignes `PRESENT` sont au niveau debug).
- Test sans carte graphique/X : `Xvfb :99` (binaire dans devprefix) +
  `--vulkan_device 1` (llvmpipe) + `DISPLAY=:99`.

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

Pour que SDL3 compile avec pipewire/pulseaudio (audio réel), il faut que
`pkg-config` trouve `libpipewire-0.3` et `libpulse` dans devprefix, puis
purger le cache CMake : `cmake -U "SDL_PIPEWIRE*" -U "SDL_PULSEAUDIO*"
-U "PC_PIPEWIRE*" -U "PC_PULSE*" ...` avant de reconfigurer.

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

## Crash restant (analyse en cours)

- SIGSEGV déterministe sous gdb : `sub_820E5E08` (tgma_recomp.20.cpp) lit le
  global `0x823DB0A0` (« périphérique audio courant ») à 0 et déséférence +20.
- Watchpoint matériel : le global alterne register (`sub_820DB780`) /
  unregister (`sub_820DB100`, met 0) 3 fois pendant l'init, dernière écriture
  = 0, puis crash ~20 s plus tard (pendant le rendu, chaînes de pipelines
  neuves → transition d'écran/music title theme probable).
- Autres variations : SIGFPE (run avec rendu 23 s), SIGBUS dans un helper
  memcpy (`sub_8230FE80`) appelé depuis l'init audio (`sub_82222BB8`), ou
  SIGBUS dans `Memory::Initialize` sous pression mémoire.
- Périphérique hôte : « System audio playback device » 6 canaux 48 kHz (le
  SDK demande 6ch et downmixe côté hôte ; au jeu le SDK annonce du stéréo,
  `XAudioGetSpeakerConfig` = 0x00010001).
- Pistes : lifecycle device audio du jeu vs émulation XAudio du SDK ;
  « Too few processor cores » (4 cœurs hôte vs 3 Xenon) peut influencer
  l'ordonnancement ; pression mémoire hôte ( voir plus haut).
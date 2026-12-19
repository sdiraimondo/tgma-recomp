# Portage ReXGlue de Tetris the Grand Master Ace (Xbox 360 → PC/Linux)

Portage du jeu vers le **SDK ReXGlue** (recompilation PPC→C++ + émulation GPU
Xbox 360 via Vulkan), approche validée après une première tentative avec un
runtime maison (projet frère `tgma-recomp`, conservé comme référence).

## État au 2026-12-19

- ✅ Codegen : `default.xex` (Title ID 434107D2) recompilé en ~105 fichiers C++
  (`rexglue codegen tgma_manifest.toml`, ~46 s), avec `config/functions.toml`
  (65 entrées, dont `0x8210DC68`).
- ✅ Build : binaire `build/tgma` (CMake + clang 18, SDK en `add_subdirectory`).
- ✅ Lancement : fenêtre SDL/X11, plugin GPU `librexgpu-xenos.so` staged,
  Vulkan (Intel HD 520 / llvmpipe).
- ✅ **Rendu** : frames 1280x720 présentées en continu (`XELOG_GPU PRESENT`),
  y compris sous Xvfb :99 + llvmpipe (~10-14 i/s).
- ✅ Audio : SDL3 rebuildé avec pipewire+pulseaudio (en-têtes/libs dev dans
  `/tmp/opencode/devprefix`, via `PKG_CONFIG_PATH`) ; auparavant seul le
  driver *dummy* était compilé et `SDL_InitSubSystem(SDL_INIT_AUDIO)`
  échouait → bourbier de violations guest `read 0x14`.
- ✅ **Stabilité** : plus de crash après ~20 s. Le SIGFPE du thread Audio
  Worker venait du FPSCR guest non initialisé sur les threads hôtes (MXCSR à
  0 = exceptions FP démasquées) ; corrigé dans le SDK local (voir plus bas).
- ✅ **Jouable au clavier** : parcours complet validé sous Xvfb + metacity —
  écran titre → Start → dialogue japonais de sélection de périphérique → A →
  création de sauvegarde → menu principal → mode de jeu → difficulté →
  Tetris en partie (TIME LIMIT/TOTAL TIME qui avancent, pièces qui tombent et
  se posent). 5078 frames PRESENT sur ~8 min 15 s, 0 violation/erreur.
- ⚠️ **Pression mémoire** : la machine (7.7 Go RAM, swap saturé) est juste pour
  le jeu + le SDK. Fermer le navigateur etc. avant de jouer.
- ℹ️ Le jeu passe par `XamShowDeviceSelectorUI` (réponse headless : HDD
  factice) puis `XamContentCreateEnumerator`/`XamEnumerate` pour lister/créer
  ses sauvegardes ; elles sont écrites dans
  `~/.local/share/tgma/<XUID>/434107D2/` (ex. `00000001/Setting/savegame.txt`).

## Version v1.0.0 (2026-12-19)

Première version finale jouable : rendu/audio OK, plus de crash, menu et
gameplay accessibles au clavier, correctif d'énumération des sauvegardes.

- Tag git : `v1.0.0`.
- Paquet binaire autonome Linux amd64 : `./make_release.sh` (défaut `v1.0.0`)
  génère `dist/tgma-v1.0.0-linux-amd64/` et son archive
  `dist/tgma-v1.0.0-linux-amd64.tar.gz` (+ SHA256).
- Le paquet contient `tgma`, `librexruntime.so`, `librexgpu-xenos.so`, les
  bibliothèques chargées dynamiquement par SDL3 (`libX11.so`,
  `libXcursor.so`, `libpipewire-0.3.so`, `libpulse.so`, etc. avec leurs liens
  non versionnés), `run.sh`,
  `run_mnk.sh`, `run_keyboard.sh`, `controls.toml`, `README.md`,
  `version.txt` et `SHA256SUMS`. Les données du jeu (XEX/assets, non libres)
  ne sont pas incluses : placer `game_data/` à côté des lanceurs ou définir
  `GAME_ROOT=/chemin/vers/iso_extract`.
- Les correctifs locaux du SDK sont archivés dans `patches/` (format
  `git format-patch`, à appliquer sur le SDK ReXGlue v0.10.0 pour reconstruire).

## Version v1.1 (traduction anglaise)

Ajoute la traduction anglaise du patch Xbox `Sakimotor/tgma_eng` intégrée
directement dans le projet (approche 2, sans delta-patch), pilotée par un
fichier `config.ini`.

- Tag git : `v1.1`.
- Paquet binaire autonome Linux amd64 : `./make_release.sh` (défaut `v1.1`)
  génère `dist/tgma-v1.1-linux-amd64/` et son archive
  `dist/tgma-v1.1-linux-amd64.tar.gz` (+ SHA256).
- Le paquet contient en plus `config.ini` (commenté, en anglais) permettant
  de choisir `language = eng` (anglais) ou `language = jap` (japonais).
- Recherche du fichier : `$TGMA_CONFIG`, puis `./config.ini`,
  `<exe_dir>/config.ini`, `<exe_dir>/../config.ini`. Aucun fichier trouvé =
  japonais par défaut (comportement v1.0.0 préservé).
- Les chaînes anglaises sont encodées en Shift-JIS dans des tables d'octets
  C++ (src/tgma_translation_data.{h,cpp}, générées) ; aucune chaîne
  japonaise n'est commise. Le patch mémoire guest s'applique dans
  `TgmaApp::OnPostLoadXexImage()` juste après `LoadXexImage()` et avant le
  lancement guest : remplacement en place pour les 294 chaînes qui tiennent
  dans leur slot existant, allocation `SystemHeapAlloc()` + mise à jour des
  15 cellules de pointeurs en big-endian pour les 14 chaînes en overflow.

## Lancement

```sh
./run_keyboard.sh             # contrôles clavier TGM Ace (recommandé)
./run_mnk.sh                  # mnk_mode avec les keybinds par défaut du SDK
./run.sh                      # lancement simple
```

Options utiles : `--vulkan_device N` (0 = Intel HD 520, 1 = llvmpipe),
`--log_level debug` (les lignes `PRESENT` sont au niveau debug).

### Contrôles clavier (`run_keyboard.sh`, configurés dans `TgmaApp::OnPreSetup`)

| Touche | Manette | Rôle dans le jeu |
|--------|---------|------------------|
| Entrée | Start | Démarrer / valider |
| Échap | Back | Retour / annuler |
| Espace | A | Confirmer / tourner la pièce |
| Retour arrière | B | Annuler |
| X / C | X / Y | Boutons X/Y |
| Q / W | LB / RB | Épaules |
| A / S | LT / RT | Gâchettes |
| F / K | Stick G/D pressé | Clics de stick |
| Flèches | Stick gauche | Déplacement / rotation |
| I/K/J/L | Stick droit | Stick droit |
| Shift+Flèches | D-pad | Croix directionnelle |

`config/controls.toml` documente la même configuration en TOML.

Notes d'utilisation et de test :

- `gpu_plugin` vaut `xenos` par défaut (dans `TgmaApp::OnPreSetup`) ; sans
  émulation GPU : écran noir + bourbier de violations.
- Un **périphérique audio doit être joignable** (pipewire/pulse via les
  sockets dans `/run/user/$UID`) : sinon le jeu spamme `read of guest 0x14`
  et ne rend jamais.
- Les logs sont écrits dans `build/logs/tgma_NNN.log`.
- **Focus SDL** : `MnkInputDriver` exige que SDL ait reçu le focus
  (`has_focus_`). Sous un serveur X sans window manager (Xvfb nu), les
  touches peuvent être ignorées : lancer un WM (ex. `metacity`) sur le
  display avant le jeu. C'est aussi nécessaire pour que le jeu reçoive le
  focus sous Xvfb.
- **Tests automatisés sous Xvfb** : llvmpipe tourne à ~10-14 i/s, donc
  `xdotool key` (appui de quelques ms) est souvent raté ; utiliser des appuis
  maintenus (~350 ms) : `xdotool keydown Space; sleep 0.35; xdotool keyup Space`.
  Les captures `xwd`/`XGetImage` sous metacity présentent un artefact de
  bouclage horizontal cyclique (phénomène de capture X11, pas un bug du jeu).
- Ne pas passer `--keybind_guide=""` en ligne de commande : la valeur vide est
  avalée par CLI11 et consomme l'argument suivant (ex. `--game_data_root`).
  Le défaut SDK est déjà vide, `run_keyboard.sh` ne l'utilise pas.
- Les scripts nettoient `/dev/shm/xenia_memory_*` (segments shm orphelins du
  SDK, cause de SIGBUS) uniquement si aucune instance `tgma` vivante ne tourne
  (les processus zombies sont ignorés par la garde).
- Test sans carte graphique/X : `Xvfb :99` (binaire dans devprefix) +
  `metacity --display :99` + `--vulkan_device 1` (llvmpipe) + `DISPLAY=:99`.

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

Après modification du SDK, cible ciblée possible depuis le build du projet :
`cmake --build build --target rexruntime -j4` (produit
`/tmp/opencode/rexglue-sdk/out/linux-amd64/librexruntime.so`).

Le SDK ReXGlue (v0.10.0, `/tmp/opencode/rexglue-sdk`) porte des correctifs
locaux pour builder sans sudo avec clang 18 et pour le jeu :

1. `CMakeLists.txt` : `add_compile_definitions(__cpp_concepts=202002L)` après
   `thirdparty` (clang 18 annonce 201907 ; l'en-tête libstdc++ `<expected>`
   exige ≥ 202002L).
2. `src/graphics/CMakeLists.txt` : includes Wayland/XCB du préfixe de dev
   (`REXGLUE_DEV_PREFIX` ou variable CMake du même nom) pour `rexgpu-xenos`.
3. `src/system/xthread.cpp` : `ctx->fpscr.InitHost()` dans
   `XHostThread::Execute()` avant l'exécution du code guest (masque les
   exceptions FP hôtes dans MXCSR ; corrige le SIGFPE du décodeur audio).
4. `src/kernel/xam/xam_enum.cpp` : `xeXamEnumerate` renvoie
   `X_ERROR_FUNCTION_FAILED` (0x65B = 1627) en cas d'échec de l'énumération,
   tout en conservant l'erreur étendue (`X_HRESULT_FROM_WIN32(result)`, ex.
   0x80070012 pour `X_ERROR_NO_MORE_FILES`) — corrige le blocage après l'appui
   sur A dans le dialogue de sélection de périphérique (voir plus bas).

Pour que SDL3 compile avec pipewire/pulseaudio (audio réel), il faut que
`pkg-config` trouve `libpipewire-0.3` et `libpulse` dans devprefix, puis
purger le cache CMake : `cmake -U "SDL_PIPEWIRE*" -U "SDL_PULSEAUDIO*"
-U "PC_PIPEWIRE*" -U "PC_PULSE*" ...` avant de reconfigurer.

## Fonctions manquantes (`config/functions.toml`)

La découverte automatique du codegen manque des cibles d'appels indirects
(stubs d'imports, tables de pointeurs). 65 entrées au total :

- 2 cibles de branches statiques (`0x820E2C40`, `0x8215DBF8`) — exigées par la
  validation du codegen.
- 62 cibles trouvées en scannant les **sections de données** de l'image guest
  dumpée à l'exécution (pointeurs u32 BE vers `.text`, hors fonctions connues,
  précédées d'une frontière `blr`/`nop`/zero/`b`). Script : voir
  `tgma-recomp/docs/NOTES.md`. Sans ces entrées le jeu meurt sur
  `InvalidFunctionTrap` (ex. `0x8233AFF8`) ou spamme des violations d'accès.
- 1 cible découverte au runtime (appui Start sur l'écran titre) :
  `0x8210DC68` (stub `li r3,0; blr`). Le codegen a été relancé et
  `build/tgma` rebuildé avec cette entrée.

## Correctifs runtime et analyse

### 1. Crash SIGFPE / stabilité (audio)

- Ancien symptôme : le jeu mourait après ~20 s de rendu (SIGFPE sur le thread
  Audio Worker dans `avcodec_open2` → `ff_mdct_init`/`cos`, ou SIGSEGV/SIGBUS
  selon timing/pression mémoire).
- Cause racine : `XHostThread::Execute()` (`src/system/xthread.cpp`) exécutait
  du code guest sans initialiser le FPSCR du contexte (`fpscr.csr` à 0). Les
  opérations FPSCR recompilées écrivaient 0 dans le MXCSR hôte → toutes les
  exceptions flottantes démasquées → SIGFPE dans libm/FFmpeg.
- Correctif : appeler `ctx->fpscr.InitHost()` avant `host_fn_()` (miroir de
  `XThread::Execute`). Le jeu tourne depuis sans crash (plus de 8 min de test
  continu, 0 erreur).

### 2. Blocage après l'appui sur A (dialogue de sélection de périphérique)

- Symptôme : écran titre → Start → dialogue japonais « データをセーブ、
  ロードするデバイスを選択してください。 Ⓐ : 確認 » → A → la boîte
  disparaît, seul le fond planète animé reste, pas de menu.
- Diagnostic : le jeu appelle `XamShowDeviceSelectorUI` (le SDK headless
  répond device 1), puis `XamContentCreateEnumerator` (0 élément, aucune
  sauvegarde) et `XamEnumerate` ; le SDK terminait l'overlapped avec
  `X_ERROR_NO_MORE_FILES` (0x12). Or la machine d'état du jeu
  (`sub_8208DEC0`, `tgma-recomp/recomp/ppc_recomp.4.cpp`) attend de
  `XamGetOverlappedResult` soit `0` (élément trouvé) soit **1627 (0x65B =
  `X_ERROR_FUNCTION_FAILED`)** pour « fin d'énumération » ; sinon elle renvoie
  « toujours en cours » et boucle indéfiniment sur l'état 2.
- Cause : régression upstream Xenia depuis le commit `e8fda58` (2020) qui a
  remplacé le retour explicite `X_ERROR_FUNCTION_FAILED` par
  `CompleteOverlappedDeferredEx`.
- Correctif : dans `xeXamEnumerate`, retourner
  `result == X_ERROR_SUCCESS ? X_ERROR_SUCCESS : X_ERROR_FUNCTION_FAILED`
  tout en gardant `extended_error = X_HRESULT_FROM_WIN32(result)`.
- Validation : après le correctif, A sur le dialogue crée la sauvegarde
  (`Registered symbolic link: save: => \Device\Content\1\`), l'énumération
  renvoie 1 élément (`result 0`), puis « 完了しました。 Ⓐ : 確認 » et le menu
  principal japonais s'affiche (ゲームモード選択 / Xbox Live に接続 /
  オプション), menant jusqu'à la partie de Tetris.

### 3. Divers

- Le jeu recrée parfois une swapchain 3000x2000 (résolution native de la
  Surface Book) au démarrage : cosmétique/sans blocage.
- Capture d'écran du rendu : `docs/screenshot_arika_intro.png`.
- Détail chronologique complet des étapes et analyses :
  `tgma-recomp/docs/NOTES.md`.

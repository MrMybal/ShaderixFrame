# Linux natif

Le portage x86-64 utilise SDL2 et DXVK Native 2.6.1 sur Vulkan, le compilateur
HLSL natif vkd3d 2.2, FFmpeg, Pango/Cairo et les appels POSIX. Il ne lance pas
Wine. Les sources épinglées, leurs empreintes et les correctifs locaux figurent
dans `linux-dependencies.lock.json`. Le backend Windows reste sélectionné sur Windows.

## Compilation sur Ubuntu 24.04

Installer les outils et en-têtes nécessaires :

```sh
sudo apt-get install build-essential cmake ninja-build meson pkg-config python3 patch \
  flex bison libjson-perl spirv-headers libsdl2-dev libvulkan-dev mesa-vulkan-drivers \
  libavformat-dev libavcodec-dev libavutil-dev libswscale-dev libswresample-dev \
  libpng-dev libgif-dev libpango1.0-dev libglib2.0-dev libcurl4-openssl-dev \
  libasound2-dev libx11-dev libxext-dev libxinerama-dev libxrandr-dev \
  libxcursor-dev libxcomposite-dev libfontconfig1-dev libgl1-mesa-dev \
  libxml2-dev libxkbcommon-dev ffmpeg zenity xdg-utils xclip wl-clipboard \
  xvfb patchelf
python3 tools/prepare_linux.py --directory build/LinuxDeps --jobs 2
python3 tools/prepare_dependencies.py --audio-only
cmake -S . -B build/LinuxRelease -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DSF_LINUX_DEPS_ROOT="$PWD/build/LinuxDeps/prefix" \
  -DSF_BUILD_VST3_WORKER=ON \
  -DSF_JUCE_SOURCE_DIR="$PWD/build/LinuxDeps/source/JUCE-91ad83ae34a81e0833b1a2b0866f54846370ae53" \
  -DSF_BUILD_LINUX_VST3_FIXTURE=ON
cmake --build build/LinuxRelease --parallel 2
xvfb-run -a env SDL_AUDIODRIVER=dummy SF_FORCE_WARP=1 \
  ctest --test-dir build/LinuxRelease --output-on-failure
```

La génération du manuel exige aussi Node.js 22 et la restauration verrouillée
indiquée dans [BUILDING.md](BUILDING.md). Sur une VM sans Node, utiliser
`-DSF_BUILD_HELP=OFF` après avoir généré et vérifié `Documentation/` sur l'hôte,
puis copier ce dossier à côté des exécutables. Ne pas empaqueter un manuel dont
les empreintes des contrats MCP ne correspondent plus aux sources.

`SF_MODELHUB_TEST_SERVICE` permet les tests isolés avec un vrai service local ;
le service ne fait pas partie du payload. Le test VST3 compile un plugin natif
propre aux tests ; aucun plugin Windows n'est chargé sur Linux.

## Exécution et paquet

Une session X11 ou Wayland avec XWayland et un pilote Vulkan sont nécessaires à
l'éditeur et aux commandes de rendu. Les commandes CLI sans GPU fonctionnent
sans affichage. `--warp` sélectionne explicitement le pilote logiciel Mesa
Lavapipe : l'option exige `mesa-vulkan-drivers`.

```sh
python3 tools/package.py --build-dir build/LinuxRelease --output-dir dist/linux
python3 tools/make_installer.py --build-dir build/LinuxRelease \
  --engine /chemin/vers/cyinstall
```

Le paquet embarque ses bibliothèques utilisateur et FFmpeg ; le chargeur glibc,
les pilotes GPU, le serveur d'affichage et les polices restent fournis par Linux.
La base actuellement utilisée est Ubuntu 24.04 / glibc 2.39. Ne pas annoncer la
compatibilité avec une distribution plus ancienne sans test sur cette base.
Les exécutables conservent leurs droits Unix. Le manifeste Linux CyInstaller
utilise les dossiers XDG et la même identité permanente que Windows.

Les validations d’installation utilisent le mode GitHub sans clé et un flux
local `CYI_RELEASES_DIR` et `CYI_SANDBOX`. Ces artefacts ne constituent pas une
release officielle. Le flux GitHub en ligne n'est validable qu'après publication
explicitement autorisée.

## Limites du portage

Les contrôles d'accessibilité des fenêtres de plugins n'ont pas encore de backend
AT-SPI ; leur liste annonce `supported:false`. Les paramètres et états de plugins
ainsi que l'automatisation ImGui restent disponibles. Les polices et leur
rasterisation diffèrent selon le système. Les tests en VM sur Lavapipe et avec
un périphérique audio factice ne valident pas les pilotes GPU matériels ni la
sortie audio physique. Les deux VM disponibles utilisent Ubuntu 24.04.5 : elles
ne constituent pas deux distributions différentes.

<table width="100%">
  <tr>
    <td width="300" align="left" valign="top">
      <a href="https://mrmybal.github.io/ShaderixFrame/Documentation.html#/fr/welcome">Documentation</a><br>
      <a href="https://mrmybal.github.io/ShaderixFrame/?lang=fr">Présentation</a><br>
      <a href="https://github.com/MrMybal/ShaderixFrame">Dépôt des sources</a><br>
      <a href="https://github.com/MrMybal/ShaderixFrame/issues">Suivi des problèmes</a><br><br>
      <sub>README</sub><br>
      <a href="README.md">English</a> · <a href="README.fr.md">Français</a>
    </td>
    <td width="40%" align="center" valign="middle">
      <img src="shaderixframe-logo-orange-sombre.png" alt="ShaderixFrame" width="192">
    </td>
    <td width="300" align="right" valign="top">
      <p><sub>Licence de l’application</sub><br><a href="LICENSE"><strong>GNU AGPL v3 uniquement</strong></a></p>
      <p><sub>Version</sub><br><a href="docs/RELEASE_0.15-alpha.4.fr.md"><strong>0.15.0-alpha.4</strong></a><br><strong>ALPHA</strong></p>
      <p><a href="https://github.com/MrMybal/ShaderixFrame/releases/tag/v0.15.0-alpha.4"><strong>Télécharger</strong></a><br><sub>Windows / Linux x64 · installation / portable</sub></p>
    </td>
  </tr>
</table>

<h1 align="center">ShaderixFrame</h1>
<p align="center">Par <a href="https://github.com/MrMybal">Cyberalien</a></p>

Un éditeur vidéo natif pour Windows et Linux (portage expérimental), consacré au montage, aux VFX en HLSL, à la
composition par calques, au motion design et au traitement audio. Assemblez des
clips sur une timeline, construisez vos graphes de traitement d’image et de son,
puis animez et exportez le résultat.

> **ALPHA · 0.15.0-alpha.4**
>
> Une version expérimentale destinée aux essais et aux retours ; les fonctions et
> la compatibilité peuvent encore évoluer. L’alpha 0.15 ajoute un assistant intégré,
> un CLI et le pilotage de l’éditeur ; cette alpha ajoute quatre profils MCP locaux,
> dont Free par défaut. Consultez les
> [notes de version et limites connues](docs/RELEASE_0.15-alpha.4.fr.md).

[![Espace de montage ShaderixFrame avec aperçu de composition, clips liés et timeline multipiste](docs/screenshots/editing.png)](docs/screenshots/editing.png)

Les captures des espaces montrent la **0.14.0-alpha.1** avec les exemples fournis ;
la capture de l’assistant montre la **0.15.0-alpha.2**.
Cliquez sur une image pour la voir en taille réelle ; les noms et titres des
projets peuvent être en français.

## L’application

Importez vidéos, images et sons, assemblez les clips liés, rognez-les ou changez
leur vitesse, puis ajoutez titres, masques et transitions. Un clip peut contenir
sa propre timeline, ses effets et ses graphes. Six espaces couvrent **Edit**,
**Effects**, **Motion**, **Color Grading**, **Audio** et **Deliver**. Les panneaux
peuvent être fermés, ancrés ou détachés sur un autre écran. L’interface démarre en
anglais ; le français est disponible dans **View > Appearance**.

Le compilateur de shaders et les algorithmes de composition de Shaderixel servent
de fondation aux graphes d’image. Les graphes de pistes traitent chaque piste,
le graphe de calques mélange leurs surfaces et les graphes de shaders définissent
les effets HLSL. CyDAW v2 apporte le moteur DSP, la validation des graphes audio
et l’analyse du signal ; CyUI fournit les composants d’interface communs.

| Composition des calques | Graphe de shaders HLSL |
| --- | --- |
| [![Graphe de calques avec entrées de pistes, corrections de couleur et nœuds de composition](docs/screenshots/layer-graph.png)](docs/screenshots/layer-graph.png) | [![Graphe de shaders avec entrée d’image, désaturation, paramètre et sortie](docs/screenshots/shader-graph.png)](docs/screenshots/shader-graph.png) |
| Mélangez les pistes et créez des branches de correction avec aperçu des nœuds. | Créez des effets en reliant nœuds de shaders et paramètres. |

| Étalonnage colorimétrique | Graphe audio DSP |
| --- | --- |
| [![Panneau d’étalonnage avec chaîne de corrections et réglages primaires](docs/screenshots/color-grading.png)](docs/screenshots/color-grading.png) | [![Graphe DSP CyDAW avec deux branches d’égalisation parallèles et une somme stéréo](docs/screenshots/audio-dsp.png)](docs/screenshots/audio-dsp.png) |
| Empilez les corrections et réglez balance, exposition et contraste. | Faites passer le son stéréo par des branches de traitement parallèles. |

| Motion design | Éditeur de clip imbriqué |
| --- | --- |
| [![Éditeur de motion design avec hiérarchie de widgets et titre sélectionné sur le canevas](docs/screenshots/motion-design.png)](docs/screenshots/motion-design.png) | [![Éditeur de clip avec aperçu de composition, timeline et forme d’onde audio propres](docs/screenshots/clip-editor.png)](docs/screenshots/clip-editor.png) |
| Disposez textes et formes avec une hiérarchie et un canevas. | Modifiez la timeline locale, la composition et les effets d’un conteneur. |

## Fonctionnalités

- **Montage :** clips vidéo/audio liés, vignettes, formes d’onde, rognage,
  changement de vitesse, timelines imbriquées, marqueurs, régions, sous-titres
  et courbes d’images clés.
- **VFX et composition :** graphes distincts pour les calques et les shaders,
  effets de pistes, 406 effets et générateurs Shaderixel, masques et transitions.
- **Couleur :** primaires, roues, courbes, sélections, masques locaux, scopes
  et LUT 1D/2D/3D. La composition interne utilise RGBA16F ; les exports PNG16
  et EXR half sont disponibles. Le décodage et l’encodage vidéo restent en 8 bits.
- **Audio :** graphes DSP CyDAW v2, 50 effets d’insertion stéréo, mixeur, bus,
  envois, automation, analyse de sonie et compensation de latence. Les plugins
  audio natifs/VST3 et le sous-ensemble OpenFX CPU RGBA pris en charge utilisent
  des processus isolés.
- **Livraison et récupération :** export MP4/WAV/AVI/PNG/EXR/GIF en arrière-plan,
  échange EDL/SRT, historique d’annulation, versions des projets et récupération
  de session.
- **Automatisation et aide :** assistant natif, CLI scriptable et MCP local configurable ;
  163 opérations métier et 23 outils d’interface, avec manuel CyDoc anglais/français
  et références publiques MCP/SDK C/C++.

### Documentation

[Ouvrir le manuel français](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/fr/welcome)
ou [read the English manual](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/en/welcome).
Les deux ouvrent le même lecteur CyDoc 0.2.0 que le logiciel, avec des entrées par
objectif, des parcours guidés, une recherche, des captures et une galerie des espaces.
Le manuel embarqué accompagne cette release. Le manuel en ligne suit le dernier déploiement Pages.

Commencez par [le premier montage](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/fr/quickstart/usage),
[le choix du graphe](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/fr/composition/graphs)
ou [le dépannage](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/fr/troubleshooting/usage).

**Help > User Manual** ouvre le fichier fourni `Documentation/Documentation.html`
par URL `file://` ; **Ctrl+F1** choisit l’aide du panneau actif. Gardez tout le
dossier `Documentation/`, dont `DocData/`, à côté de l’exécutable. La lecture
fonctionne hors ligne, sans serveur, CDN ni environnement Node. **Ctrl+K** lance
la recherche ; images et schémas s’agrandissent dans la fenêtre et **Imprimer le guide**
ouvre le guide illustré. Les tutoriels indiquent les résultats attendus et le dépannage
de chaque étape. Le graphe audio parallèle propose une vue textuelle et un mode
d’exploration facultatif.

---

## Installation

ShaderixFrame 0.15.0-alpha.4 est disponible pour **Windows 10/11 x64 (Direct3D 11)** et **Linux x64 expérimental (Vulkan, glibc 2.39+)**. Linux nécessite un bureau X11/Wayland avec XWayland, un pilote Vulkan et des polices. Les paquets incluent éditeur, CLI, workers, exemples et manuel hors ligne complet.

| Système | Installation | Portable |
| --- | --- | --- |
| Windows x64 | [Setup par utilisateur](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.4/ShaderixFrame-0.15.0-alpha.4-win-x64-setup.exe) | [ZIP portable complet](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.4/ShaderixFrame-0.15.0-alpha.4-win-x64-portable.zip) |
| Linux x64 | [Setup `.run`](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.4/ShaderixFrame-0.15.0-alpha.4-linux-x64-setup.run) · [`.deb` local](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.4/ShaderixFrame-0.15.0-alpha.4-linux-x64.deb) | [ZIP portable complet](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.4/ShaderixFrame-0.15.0-alpha.4-linux-x64-portable.zip) |

1. Lancez le setup ou extrayez le **ZIP portable complet** dans son propre dossier accessible en écriture. Windows et `.run` s’installent par défaut pour le compte courant ; `sudo apt install ./FICHIER.deb` exige des droits administrateur. Aucun dépôt APT éditeur n’est ajouté.
2. Lancez `ShaderixFrame.exe` sous Windows ou `./ShaderixFrame` sous Linux. Ouvrez **File > Open Project**, puis `examples/CutStudy.sframe`, ou importez avec **Ctrl+I**.
3. Utilisez **Help > Check for Updates**. Chaque installation ou copie portable gérée utilise son propre moteur `_cyinstall/`. Les réglages et données de l’assistant portables résident dans **UserData/** et suivent la copie déplacée. Gardez projets et médias personnels hors des fichiers du programme, ou dans `Projects/` et `Media/` du portable.

Les setups Windows et `.run` proposent le dossier **ShaderixFrame** sous le même parent des programmes du compte et permettent de choisir un autre emplacement autorisé. Les paquets 0.15.0-alpha.4 corrigés réutilisent les binaires applicatifs validés. Les installations existantes gardent leur dossier ; pour le changer, suivez la [désinstallation/réinstallation contrôlée](docs/CYINSTALLER.fr.md#donnees-et-premiere-migration), en conservant configuration et données. Ne renommez pas un dossier installé et ne modifiez pas son reçu.

Les mises à jour utilisent le **mode GitHub : HTTPS et SHA-256**, sans signature Ed25519 de release. Les exécutables Windows ne portent pas de signature Authenticode. `*-portable.zip` est le téléchargement utilisateur ; `*-portable-payload.zip` et le ZIP payload de plateforme sont destinés à l’updater. Gardez tous les fichiers du portable extrait ensemble.

Pour un ancien portable/setup alpha.2, ou une installation de développement non publiée ayant adopté Ed25519, suivez [l’installation et la migration](docs/CYINSTALLER.fr.md). Une mise à jour ordinaire ne doit pas affaiblir une politique de confiance signée existante. Les [sommes de contrôle](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.4/SHA256SUMS.txt) et les [sources correspondantes avec JUCE](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.4/ShaderixFrame-0.15.0-alpha.4-source.zip) accompagnent la release. Consultez les [limites connues](docs/RELEASE_0.15-alpha.4.fr.md#limites-connues) et les [prérequis Linux](docs/LINUX.md).

## Assistant, CLI et MCP

L’assistant pilote aussi l’interface ouverte : modes, panneaux détachables, navigation,
préférences, raccourcis, brouillons de clips imbriqués et contrôles visibles. Le CLI/MCP
connecté partage ces outils et leurs droits. Les contrôles natifs des plugins utilisent
l’accessibilité Windows lorsqu’elle est prise en charge. Voir **Pilotage de l’interface**
dans le manuel embarqué.

ShaderixFrame 0.15.0-alpha.4 intègre **CyMCPSDK 0.7.5** (`35d2d4f`) pour un assistant
natif, `ShaderixFrameCLI.exe` sans fenêtre et l’accès MCP loopback configurable à un
éditeur ouvert. Le même registre conserve les 163 opérations de montage. Ouvrez
**View > Assistant** ou lancez `--assistant`, puis configurez un fournisseur installé
ou un service de modèles local. Modèles et identifiants restent séparés.
L’assistant et le compagnon console sont inclus dans les paquets de l’alpha 0.15.

Les sources actuelles intègrent aussi le client C++ CyModelHub. Dans les réglages
de l’assistant, ouvrez **CyModelHub**, sélectionnez un GGUF texte partagé et
**Utiliser le GGUF sélectionné**. Indiquez un `llama-server` installé dans les
réglages de connexion des modèles. Le moteur lit directement le chemin partagé,
sans copie ni téléchargement. Voir [les modèles partagés](docs/CYMODELHUB.md).

[![Panneau Assistant natif à côté de la composition et de la timeline dans ShaderixFrame alpha 0.15](docs/screenshots/assistant-fr.png)](docs/screenshots/assistant-fr.png)

```powershell
ShaderixFrameCLI.exe list
ShaderixFrameCLI.exe describe set_sequence
ShaderixFrameCLI.exe invoke status --project=examples/CutStudy.sframe --warp
```

Dans **Help > User Manual**, consultez **Automatisation MCP intégrée** pour le chat,
les droits, l’historique, le choix d’instance, les appels JSON et les options
indépendantes. Ce guide est fourni avec l’application ;
`docs/assistant-config.example.json` est l’exemple de configuration d’exécution.
Les options existantes, dont `--mcp`, sont conservées.

Free est le profil MCP par défaut : après **Démarrer le MCP local**, copiez l’adresse
MCP et connectez-vous sans jeton ni confirmation supplémentaire. **Local contrôlé**,
**Jeton seul** et **Protégé** restent disponibles par `access_profile` ou
`--mcp-profile`. Les choix explicites sont conservés ; les configurations sans profil
utilisent Free. Le manuel embarqué détaille les quatre profils.

## Sources, compilation et bibliothèques nécessaires

<details>
<summary>Compiler l’application Windows depuis les sources</summary>

Utilisez Windows x64, **Visual Studio 2022 avec les outils C++ x64**,
**CMake 3.24+**, **Ninja**, **Python 3** et **Node.js 22+ / npm**. Node sert
à générer l’aide ; ni l’application installée ni le lecteur n’en ont besoin.

```powershell
git clone https://github.com/MrMybal/ShaderixFrame.git
cd ShaderixFrame
npm ci --prefix .CyDocBuild --omit=peer --ignore-scripts
python tools/prepare_dependencies.py --audio-only
.\build.bat Release --safe-compile
```

Cette commande compile Release sans lancer les exécutables de test. L’application
obtenue est `build/Release/ShaderixFrame.exe`. Les sources de CyUI, Shaderixel,
CyDAW v2, Dear ImGui et OpenFX sont verrouillées dans `vendor/` ; CyDoc utilise
une archive locale et un fichier de verrouillage npm dans `.CyDocBuild/`.
Leurs licences sont répertoriées ci-dessous.

Le processus VST3 optionnel nécessite JUCE 8.0.15. Restaurez le processus compatible
depuis le ZIP portable publié, ou recompilez-le depuis l’archive complète des sources
correspondantes. Le [guide de compilation](docs/BUILDING.md), en anglais, détaille
ces étapes, les tests et la création des paquets. Le moteur audio/DSP natif et
l’hébergement OFX se compilent sans ce processus optionnel.

Pour régénérer et vérifier les deux langues de la documentation :

```powershell
python tools/build_cydoc.py --check --test
```

Le même export est fourni localement et déployé avec la présentation par le workflow
GitHub Actions. Consultez l’[outillage documentaire](.CyDocBuild/README.md) pour
la rédaction et le [SDK natif](sdk/README.md) pour les contrats des plugins ;
ces guides de développement sont en anglais. Les résultats de compilation,
médias générés et téléchargements optionnels restent hors de Git ; Git LFS
n’est pas nécessaire.

Pour générer la présentation locale complète en anglais/français, avec une copie
de ce lecteur, lancez `node website/build.mjs`. Le [guide de génération et d’aperçu](website/README.md),
en anglais, décrit son utilisation. Le résultat autonome est dans `dist/website/`.
`node website/pages.mjs` assemble aussi `dist/pages/` pour la publication, en
conservant les adresses existantes du manuel.

</details>

---

## Licence

**Le code et la documentation propres à ShaderixFrame utilisent [GNU AGPL version 3 uniquement](LICENSE)
(`AGPL-3.0-only`).** Copyright © 2026 Cyberalien. Les composants tiers conservent
leurs conditions. Consultez les [licences et sources correspondantes](docs/LICENSING.md).

### Application et composants natifs

| Bibliothèque · sources | Licence · texte | Utilisation / périmètre |
| --- | --- | --- |
| [Copie de Shaderixel](vendor/shaderixel) | [Copies autorisées par le propriétaire et provenance](NOTICE.md) | Compilateur de shaders, code de graphes/composition et bibliothèque d’effets ; sources fournies. |
| [Copie de CyDAW v2](vendor/cydaw2) | [GNU AGPL v3](vendor/cydaw2/LICENSE) | Moteur DSP, validation des graphes, analyse et sources du processus VST3. |
| [CyUI 1.3.0](https://github.com/MrMybal/CyUI) | [MIT](vendor/cyui/LICENSE) | Modules d’interface native ; sources verrouillées fournies. L’accès au dépôt amont peut nécessiter une autorisation. |
| [Client CyModelHub 0.1.2](https://github.com/MrMybal/CyModelHub) | [MIT](vendor/cymodelhub/LICENSE-MIT) | Client C++ verrouillé uniquement ; le service Hub séparé et les poids ne sont pas fournis. |
| [Dear ImGui](https://github.com/ocornut/imgui) | [MIT](vendor/imgui/LICENSE.txt) | Ancrage et interface native ; l’application fournit une cible partagée unique. |
| [Composants texte/syntaxe de CyUI](vendor/cyui/THIRD_PARTY_NOTICES.md) | [MIT et notices permissives de type HPND](vendor/cyui/THIRD_PARTY_NOTICES.md) | TextEditor, Lexilla, en-têtes Scintilla et données SciTE utilisés par l’éditeur de code. |
| [JUCE 8.0.15](https://github.com/juce-framework/JUCE) | [Double licence AGPL v3 / commerciale](vendor/juce-license/LICENSE.md) ; option AGPL utilisée ici | Processus VST3 uniquement ; sources exactes et notices des dépendances fournies avec les sources correspondantes. |
| [OpenFX](https://github.com/AcademySoftwareFoundation/openfx) | [BSD-3-Clause](vendor/openfx/LICENSE.md) | En-têtes OFX natifs et intégration de l’hôte ; certains exemples servent aussi aux tests de développement. |
| [CyDoc 0.2.0](https://github.com/MrMybal/CyDoc) | [MIT](.CyDocBuild/vendor/cydoc/LICENSE) | Lecteur hors ligne image/galerie/graphe et utilitaire natif de liens ; outils de génération séparés. |
| [CyInstaller 0.1.0](https://github.com/MrMybal/CyInstaller) | [MIT](.cyinstaller/notices/LICENSE) | Installation et mises à jour ; mode GitHub/HTTPS/SHA-256 sans clé éditeur. |
| [CyMCPSDK 0.7.5](https://github.com/MrMybal/CyMCPSDK) | [MIT](vendor/cymcp/LICENSE) | Sources de développement verrouillées pour les opérations, MCP local, les fournisseurs et ChatUI natif ; voir la [provenance](cymcp.lock.json). |

Les API Windows fournissent D3D11, Media Foundation, WIC et les polices système.
Les polices système et plugins tiers des utilisateurs ne sont pas redistribués.
Les intégrations optionnelles CEF/navigateur et Unreal de CyUI ne sont pas utilisées ;
le manuel n’inclut pas d’environnement Three.js.

### Génération et vérification de la documentation

| Bibliothèque · sources | Licence · texte | Utilisation / périmètre |
| --- | --- | --- |
| [marked 17.0.6](https://github.com/markedjs/marked) | [MIT](https://github.com/markedjs/marked/blob/v17.0.6/LICENSE.md) | Compilation Markdown lors de la génération, via le paquet CyDoc verrouillé. |
| [PrismJS 1.30.0](https://github.com/PrismJS/prism) | [MIT](https://github.com/PrismJS/prism/blob/v1.30.0/LICENSE) | Coloration syntaxique lors de la génération. |
| [esbuild 0.25.12](https://github.com/evanw/esbuild) | [MIT](https://github.com/evanw/esbuild/blob/v0.25.12/LICENSE.md) | Assemblage de la documentation lors de la génération. |
| [Happy DOM 21.0.4](https://github.com/capricorn86/happy-dom) | [MIT](https://github.com/capricorn86/happy-dom/blob/v21.0.4/LICENSE) | Vérifications DOM de développement ; absent de l’application et du lecteur distribués. |
| [Playwright Core 1.65.1](https://github.com/microsoft/playwright) | [Apache-2.0](https://github.com/microsoft/playwright/blob/main/LICENSE) | Vérification du lecteur hors ligne avec un navigateur installé sans interface ; outil de développement non distribué. |

Ces tableaux répertorient les composants principaux, pas toutes les dépendances
transitives. Conservez [NOTICE.md](NOTICE.md), les [notices des composants CyUI](vendor/cyui/THIRD_PARTY_NOTICES.md)
et tous les fichiers de licence fournis avec les sources et les paquets Windows.

## Références et liens

- [Présentation interactive](https://mrmybal.github.io/ShaderixFrame/?lang=fr)
  · [English showcase](https://mrmybal.github.io/ShaderixFrame/?lang=en).
- [Documentation française](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/fr/welcome)
  · [English documentation](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/en/welcome).
- [Notes de version et limites](docs/RELEASE_0.15-alpha.4.fr.md)
  · [Téléchargements](https://github.com/MrMybal/ShaderixFrame/releases/tag/v0.15.0-alpha.4).
- [Référence MCP et SDK](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/fr/api-links)
  · [Guide de compilation en anglais](docs/BUILDING.md).
- [Dépôt des sources](https://github.com/MrMybal/ShaderixFrame)
  · [Suivi des problèmes](https://github.com/MrMybal/ShaderixFrame/issues).

Linux native build and validation: [docs/LINUX.md](docs/LINUX.md).

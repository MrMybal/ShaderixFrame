# ShaderixFrame 0.15.0-alpha.4

Version expérimentale pour essais et retours. Elle rassemble le port Linux natif,
les intégrations actuelles de montage/assistant et le manuel CyDoc 0.2.0.

## Changements

Correction du paquetage : les setups Windows et `.run` proposent désormais
`ShaderixFrame` sous le même parent des programmes du compte, avec choix d’un
autre emplacement. Version et binaires applicatifs inchangés. Les installations
existantes gardent leur chemin enregistré ; la procédure de déplacement contrôlé
figure dans le guide d’installation.

- Setup Windows x64 et portable autonome complet.
- Éditeur et CLI Linux x64 natifs expérimentaux, rendu Vulkan, médias FFmpeg,
  audio stéréo, workers de plugins, installateurs .run/.deb et portable complet.
- Mises à jour CyInstaller en mode GitHub par HTTPS et SHA-256, sans clé de
  signature. Identifiant permanent et dossiers de configuration Windows/XDG conservés.
- Confirmation du démarrage, enregistrement/fermeture/relance normale et retour
  arrière disponible ; données et état du portable suivent le dossier dans UserData/.
- CyUI 1.3.0, CyMCPSDK 0.7.5, sélection GGUF partagée via CyModelHub et manuel
  CyDoc 0.2.0 bilingue avec parcours guidés, résultats attendus et schémas clarifiés.

## Installation et migration

Utilisez le setup de la plateforme ou `*-portable.zip` depuis la
[release](https://github.com/MrMybal/ShaderixFrame/releases/tag/v0.15.0-alpha.4).
Les ZIP payloads portables sont destinés à l’updater. Gardez les dossiers extraits
complets. Consultez [installation, vérifications et migration](CYINSTALLER.fr.md).
Une copie alpha.2 nécessite une première installation explicite ou l’extraction
du nouveau portable. Une copie de développement déjà passée à Ed25519 ne peut
pas réduire sa confiance par une mise à jour GitHub ordinaire ; conservez les
données et réinstallez explicitement selon la procédure documentée.

## Limites connues

- Logiciel alpha : sauvegardez vos projets séparément et gardez les médias originaux.
- Windows 10/11 x64 et D3D11 ; exécutables sans signature Authenticode.
- Linux x64 expérimental : runtime pour glibc 2.39+, bureau, XWayland, pilote
  Vulkan et polices requis. Les essais WSL/GPU logiciel/audio factice ne valident
  ni les pilotes vidéo matériels ni les sorties audio physiques.
- Son stéréo, vidéo décodée/encodée en 8 bits, composition interne RGBA16F ;
  sous-ensemble OFX et scopes SDR, sans chaîne OCIO/ACES/HDR complète.
- Les plugins Windows ne fonctionnent pas dans les workers Linux natifs. Pas de
  backend AT-SPI pour les fenêtres de plugins ; paramètres et états restent pilotables.
- Modèles, identifiants de fournisseurs et plugins tiers restent à fournir.
- Le mode GitHub vérifie HTTPS et SHA-256, sans signature Ed25519. Les mises à
  jour en ligne exigent des assets accessibles sans authentification.

Signalez les problèmes reproductibles dans le
[suivi des problèmes](https://github.com/MrMybal/ShaderixFrame/issues).

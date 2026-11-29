# Installation et mises à jour CyInstaller

[English](CYINSTALLER.md)

ShaderixFrame **0.15.0-alpha.4** utilise CyInstaller **0.1.0** officiel, révision
`410d520`, sous Windows x64, Linux x64 natif et en portable autonome. L’identifiant
permanent reste `mrmybal.shaderixframe`, le dépôt public de distribution
`MrMybal/ShaderixFrame` et le canal des versions alpha **beta**.

## Fonctionnement

**Help > Check for Updates**, la palette de commandes et `--check-updates`
emploient le moteur `_cyinstall/cyinstall` et `cyinstall-ui` de cette copie,
avec `.exe` sous Windows. CyInstaller choisit la version, télécharge, vérifie
HTTPS/SHA-256, attend la fermeture normale, remplace les fichiers et relance.
L’application traite `--cy-updated-from VERSION`, le suivi de démarrage et sa
confirmation. Les appels SDK/MCP cachés transitoires ne comptent pas comme
tentatives de démarrage ; `--installer-report=FICHIER` active ce cycle pour un
exemplaire caché de test.

La fenêtre prépare les fichiers pendant que l’éditeur reste ouvert. Les choix
Save, Discard et Cancel protègent les projets modifiés et les compositions
imbriquées. Un enregistrement échoué ou annulé garde l’éditeur ouvert. Le code
103 ouvre le relais de retour arrière. Un contrôle échoué reste une erreur.

## Politique de vérification

Le manifeste contient explicitement `"signing": {"mode": "github"}`. Ce mode
emploie le dépôt configuré, HTTPS et SHA-256, sans signature Ed25519 de release,
clé de signature ou workflow de signature. L’application et les setups Windows
ne sont pas signés par Authenticode. Les archives des moteurs sont vérifiées
contre les empreintes de leur release GitHub et SHA256SUMS avant exécution ;
`.cyinstaller/engine*.lock.json` conserve les empreintes binaires exactes.

Le setup alpha.2 publié était un extracteur C# sans reçu CyInstaller ni politique
Ed25519 adoptée ; il nécessite une première migration explicite. Les paquets de
développement alpha.3 signés n’ont pas été publiés comme release applicative.
Une installation ayant adopté Ed25519 ou une autorité racine refuse une baisse
de confiance par mise à jour GitHub ordinaire. Ne modifiez pas son reçu ou sa
politique. Sauvegardez, fermez l’éditeur, employez son désinstalleur de confiance
en gardant configuration/données, puis installez explicitement le nouveau setup
dans un dossier vide. Cette réinstallation constitue un nouveau choix de confiance.

<a id="donnees-et-premiere-migration"></a>

## Données et première migration

Windows conserve `%LOCALAPPDATA%/ShaderixFrame` pour les réglages, ses sous-dossiers
`data`, `cache`, `logs` et l’organisation existante de l’assistant. Linux conserve
`XDG_CONFIG_HOME/ShaderixFrame`, `XDG_DATA_HOME/ShaderixFrame`,
`XDG_CACHE_HOME/ShaderixFrame` et `XDG_STATE_HOME/ShaderixFrame/logs`, avec les
emplacements habituels du dossier personnel si ces variables ne sont pas définies.
Ces chemins XDG s’appliquent également au `.deb` : son reçu appartenant au paquet
sous `/opt/mrmybal.shaderixframe` ne définit pas de chemins par utilisateur. Le
manifeste commun déclare les catégories config/data/cache/logs correspondantes.

Les setups Windows et `.run` proposent **ShaderixFrame** sous le même parent des
programmes du compte : `%LOCALAPPDATA%/Programs/ShaderixFrame` sous Windows,
`~/.local/opt/ShaderixFrame` sous Linux. Le manifeste omet `install.default_dir`
pour utiliser `{programs}/{app.name}` et conserve `install.allow_custom_dir: true`.
La page du dossier permet un autre emplacement accessible, sous réserve des
permissions ; Program Files n’est pas imposé. Les raccourcis et le nom affiché
pour la désinstallation restent **ShaderixFrame**. Le `.deb` conserve sa racine
fixe `/opt/mrmybal.shaderixframe`, gérée par APT.

Cette correction ne déplace **aucune installation existante**. Une copie dans
`ShaderixFrame-CyInstaller` reste valide ; son moteur garde le chemin enregistré.
Pour changer son emplacement :

1. Enregistrez, fermez l’éditeur et sauvegardez projets, médias, réglages et
   fichiers placés dans le dossier du programme hors des deux dossiers concernés.
2. Lancez le désinstalleur ou la maintenance de cette installation. Conservez
   **configuration et données**. Depuis le dossier installé, utilisez
   `.\_cyinstall\cyinstall.exe --yes uninstall --clean --keep config,data` sous
   Windows ou `./_cyinstall/cyinstall --yes uninstall --clean --keep config,data`
   sous Linux.
3. Vérifiez que la destination voulue est vide, sans supprimer de fichiers
   utilisateur non identifiés. Lancez le setup corrigé pour le même compte et
   choisissez le dossier normal ShaderixFrame ou un autre emplacement autorisé.
4. Rouvrez le projet enregistré et vérifiez les réglages et données avant de
   retirer la sauvegarde. Ne renommez jamais le dossier installé et ne réécrivez
   ni son reçu ni son registre pour simuler un déplacement.

La correction conserve **0.15.0-alpha.4** et les binaires applicatifs validés.
Remplacer les assets ne provoque pas une montée de version chez les utilisateurs
déjà en alpha.4. Les mises à jour ordinaires et réparations conservent le dossier
enregistré ; le changer nécessite la procédure ci-dessus.

Une première installation refuse une cible occupée. Pour migrer un ancien
portable, extrayez le portable géré dans un dossier distinct puis copiez
explicitement les réglages de montage connus et les fichiers de récupération :

```sh
python tools/migrate_legacy.py --source chemin/ancien/ShaderixFrame --installation chemin/nouveau/ShaderixFrame
```

L’outil valide le reçu de destination, accepte les chemins portables relatifs,
n’écrase pas les réglages déjà présents et garde les originaux. Il ne transfère
pas silencieusement médias, projets, identifiants ou profils partagés de
l’assistant. Configurez le fournisseur dans la nouvelle copie, ou gardez une
sauvegarde privée pour un transfert manuel explicite. Aucun identifiant ne doit
figurer dans un payload de release.

## Portables autonomes

Extrayez intégralement `*-portable.zip` dans un dossier dédié accessible en
écriture. `_cyinstall/portable.json` identifie le portable ; `app-install.json`
contient `portable: true` et `install_dir: "."`. L’adaptateur vérifie l’identité,
les moteurs locaux et les limites des chemins, liens symboliques compris. Il
résout les chemins depuis le dossier réel de l’exécutable et ne recherche pas
une autre installation par identifiant.

Configuration, historique de l’assistant, données, cache et journaux résident
dans `UserData/`. `Projects/`, `Media/`, leurs variantes minuscules et les chemins
de réglages/récupération déclarés sont préservés. Déplacer le dossier garde son
updater, ses données, son état et son historique de retour arrière. Les médias,
modèles et fournisseurs externes peuvent nécessiter une reconnexion.
`CyInstallerUpdate` ouvre aussi directement le moteur embarqué.
`*-portable-payload.zip` est destiné à l’updater, pas au téléchargement utilisateur.

## Génération locale

Utilisez les CLI/UI natifs épinglés. Le script de release n’accepte pas `--key`
et retire les variables d’environnement de clés étrangères avant de lancer le
moteur. Une correction de paquetage réutilise le payload de la release validée
avec `--app-dir`, après actualisation de ses documents :

```sh
python tools/make_installer.py --app-dir chemin/payload --engine chemin/cyinstall --out dist/release/plateforme
```

Sous Windows, le moteur est `cyinstall.exe`. Pour une compilation applicative
réellement nouvelle, utilisez `--build-dir build/Release` ou `build/LinuxRelease`.
La version est vérifiée dans le binaire, pas déduite de son nom.

Le manifeste canonique `.cyinstaller/cyinstaller.json` et l’ancien alias Linux
restent identiques. Les formats Linux comprennent `.run` et `.deb` ; APT installe
le fichier local vérifié sans dépôt éditeur. Le script conserve le canal beta
dans le setup en ligne et vérifie l’inventaire du runtime Linux.

Réunissez les plateformes dans une seule release avec manifeste commun et
`update.json.assets` fusionné. Validez tailles et SHA-256, puis régénérez SHA256SUMS.
Publiez ensemble portables complets, payloads normaux/portables, moteurs,
manifeste, métadonnées et installateurs, ainsi que sources correspondantes et
notices. Ne fabriquez pas de reçu.

## Vérification

Employez des racines `CYI_SANDBOX` et `CYI_RELEASES_DIR` isolées. Testez setup,
démarrage/confirmation, commande applicative de mise à jour, annulation,
protection du travail modifié, téléchargement, application/relance,
`--cy-updated-from`, refus d’un payload altéré, conservation des données et retour
arrière. Testez aussi deux portables à côté d’une installation distincte avec
déplacement/mise à jour/déplacement/retour arrière. Gardez les rapports privés.

Pour une correction de paquetage sans nouvelle version, vérifiez que
`update --apply` indique la version inchangée comme à jour et garde son reçu et son
dossier intacts. Testez les destinations par défaut/personnalisées et une
désinstallation/réinstallation explicite conservant les données pour changer un
ancien dossier suffixé.

Sous Linux, utilisez le WSL Ubuntu existant, Vulkan Lavapipe, Xvfb et un audio
factice. Testez les vrais `.run`, portables et `.deb` dans un environnement sans
paquet ShaderixFrame existant. Vérifiez l’identité du paquet, les données XDG et
l’absence de dépôt APT éditeur. Ces essais ne valident pas les pilotes GPU ni
les sorties audio physiques. Voir les [prérequis Linux](LINUX.md).

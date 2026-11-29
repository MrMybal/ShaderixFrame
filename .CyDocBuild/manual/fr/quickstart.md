---
id: quickstart
title: Premier montage
description: Un parcours complet, d’un exemple ou d’un média importé jusqu’au projet enregistré et à la vidéo exportée.
section: Guide utilisateur
parent: welcome
previous: welcome#start
next: workspaces
order: 1
sourceRevision: 7
---

**Objectif :** modifier un exemple, ajouter un titre et produire une vidéo. **Prérequis :** une copie fonctionnelle de ShaderixFrame avec le dossier `examples/` complet, ou vos propres médias lisibles. Les noms de menus ci-dessous suivent l’interface anglaise par défaut.

## Réaliser le premier montage {#usage}

```steps
{"items": [{"title": "Ouvrir un projet d’exercice", "body": "Choisissez **File > Open Project**, puis `examples/CutStudy.sframe`. Enregistrez une copie sous un nouveau nom. Pour vos propres médias, commencez par **File > New from Template**, puis importez avec **Ctrl+I**.", "result": "Des clips apparaissent sur la timeline et une image s’affiche en plaçant la tête dans un clip, vers quatre secondes dans l’exemple.", "troubleshooting": "Si l’aperçu reste noir, dépassez le fondu et consultez [les problèmes d’aperçu et de médias](doc:troubleshooting#preview)."}, {"title": "Lire, rogner et couper", "body": "**Espace** lance ou arrête la lecture. Sélectionnez un clip et glissez un bord pour le rogner. Placez la tête dans le clip et appuyez sur **S** pour le couper ; **Ctrl+Z** annule cet essai.", "result": "Le bord ou la coupe change à l’instant choisi. L’image et le son liés restent ensemble.", "troubleshooting": "Cliquez dans la timeline avant les raccourcis et vérifiez que les pistes sont déverrouillées. Voir [le montage lié](doc:editing#usage)."}, {"title": "Ajuster l’image sélectionnée", "body": "Sélectionnez un clip vidéo, ouvrez **Properties** et changez sa position, son échelle ou son opacité. Modifiez un réglage à la fois et comparez la composition.", "result": "Seul le clip sélectionné change. L’échelle du clip modifie le contenu rendu.", "troubleshooting": "Si vous avez seulement agrandi la vue, la taille exportée n’a pas changé. Voir [le zoom du visualiseur](doc:composition#usage)."}, {"title": "Ajouter un titre lisible", "body": "Ajoutez un titre depuis le menu d’ajout de la timeline. Modifiez son texte dans **Properties**, puis placez et rognez le clip de titre pour recouvrir l’image. Pour animer une valeur, utilisez **K** près du paramètre à deux instants différents.", "result": "Le titre apparaît pendant son intervalle ; un paramètre animé varie entre les deux instants.", "troubleshooting": "Vérifiez l’intervalle, l’opacité et la position du titre. Poursuivez avec [les titres](doc:titles) ou [les images clés](doc:animation)."}, {"title": "Enregistrer et produire une vidéo", "body": "Enregistrez avec **Ctrl+S** dans un projet `.sframe`. Ouvrez **Exports**, choisissez **MP4 H264/AAC**, une destination et lancez le travail. Relisez le fichier une fois terminé.", "result": "Vous disposez d’un projet modifiable et d’une vidéo distincte avec image et son.", "troubleshooting": "Si l’intervalle ou le résultat est inattendu, consultez [les réglages d’export](doc:export#usage). Les modifications ultérieures exigent un nouvel export."}]}
```

```image
{"id": "quickstart-image-1", "src": "assets/editing.png", "alt": "Montage lié avec titres, images procédurales et forme d’onde audio.", "controls": "minimal"}
```

```callout
{"type": "note", "title": "Projet et vidéo", "body": "Enregistrer le projet ne crée pas une vidéo et ne copie pas tous les médias. Gardez les fichiers sources accessibles, ou [rassemblez les médias](doc:projects#usage) avant de changer d’ordinateur."}
```

## Installation et mises à jour {#updates}

Les setups Windows et `.run` proposent le dossier **ShaderixFrame** sous le parent habituel des programmes du compte. La page du dossier permet de choisir un autre emplacement où vous avez les droits nécessaires. Le `.deb` conserve son emplacement fixe géré par APT.

Une installation existante, y compris dans `ShaderixFrame-CyInstaller`, garde son chemin enregistré. Pour le changer, enregistrez puis fermez l’éditeur, sauvegardez projets, médias et fichiers placés près du programme hors des deux dossiers d’installation, puis utilisez le désinstalleur de cette copie en conservant **configuration et données**. Réinstallez dans le dossier normal ShaderixFrame vide ou dans l’emplacement choisi, puis vérifiez votre projet et vos réglages. Ne renommez pas un dossier installé et ne modifiez pas son reçu. Les paquets 0.15.0-alpha.4 corrigés réutilisent les mêmes binaires applicatifs et ne provoquent pas de montée de version automatique.

Les installations et portables gérés utilisent **Help > Check for Updates**. Le moteur local **_cyinstall/** assure le choix de version, le téléchargement, les vérifications, la fermeture normale, la relance, la confirmation du démarrage et le retour arrière. **Plus tard** garde l’éditeur ouvert. Si du travail reste non enregistré, choisissez **Enregistrer**, **Abandonner** ou **Annuler** ; l’enregistrement inclut les brouillons imbriqués et son échec ou son annulation garde l’éditeur ouvert.

L’alpha utilise le canal **beta**. Les releases adoptent le **mode GitHub**, avec HTTPS et vérification SHA-256, sans signature Ed25519. Un moteur manquant demande une réparation ou une nouvelle extraction portable complète. Le portable conserve configuration, historique de l’assistant, données, cache et journaux dans **UserData/**. Son propre updater suit le dossier déplacé et ne met pas à jour une autre copie.

Pour un ancien portable alpha.2, extrayez le nouveau dans un dossier distinct et copiez explicitement les réglages/récupérations connus avec l’outil de migration décrit dans le guide d’installation ; gardez originaux et médias. Aucun réglage n’est déplacé silencieusement. Une installation de développement ayant adopté Ed25519 ne peut pas réduire sa confiance par une mise à jour GitHub ordinaire : sauvegardez, utilisez sa désinstallation de confiance en conservant configuration/données, puis installez explicitement le nouveau setup.

[Choisir un autre exercice](doc:examples) · [Réglages et formats d’export](doc:export)

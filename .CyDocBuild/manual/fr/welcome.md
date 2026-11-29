---
id: welcome
title: Découvrir ShaderixFrame
description: Apprenez le montage, la composition par nœuds, l’animation et l’audio dans ShaderixFrame. Ce manuel fonctionne entièrement hors ligne.
section: Guide utilisateur
previous:
next: quickstart#usage
order: 0
sourceRevision: 7
---

ShaderixFrame est un éditeur vidéo pour assembler des clips, composer des images, animer des titres et mixer du son stéréo. Commencez par un exemple, réalisez une petite modification et exportez une vidéo avant d’explorer les espaces spécialisés.

## Choisir un point de départ {#start}

| Votre objectif | Commencer ici | Poursuivre avec |
| --- | --- | --- |
| Réaliser une première vidéo | [Premier montage](doc:quickstart#usage) | [Export et livraison](doc:export) |
| Organiser les médias et les coupes | [Projets et médias](doc:projects) | [Timeline](doc:timeline), [rognage](doc:editing) |
| Construire une image ou un effet | [Composition](doc:composition#graphs) | [Layer Graph](doc:layers), [Shader Graph](doc:shaders) |
| Animer des titres ou des mises en page | [Motion design](doc:motion) | [Titres](doc:titles), [images clés](doc:animation) |
| Équilibrer l’image et le son | [Étalonnage](doc:grading) | [Montage audio](doc:audio-edit), [mixeur](doc:mixer) |
| Piloter l’éditeur avec un assistant | [Assistant, CLI et MCP](doc:mcp) | [Référence des API publiques](doc:api-links) |
| Corriger un résultat inattendu | [Dépannage](doc:troubleshooting#usage) | [Enregistrement et récupération](doc:recovery) |

```callout
{"type": "note", "title": "Quelle version ce guide décrit-il ?", "body": "Ce manuel accompagne **0.15.0-alpha.4**, avec installations Windows/Linux gérées et portables autonomes. Les exemples et captures peuvent contenir des noms et titres de projets français, indépendants de la langue de l’interface."}
```

## Lire le manuel et s’y repérer {#usage}

Ouvrez **Help > User Manual** pour cette présentation, ou **Ctrl+F1** pour l’aide du panneau actif. **F1** seul passe à l’espace Edit. Le fichier installé `Documentation/Documentation.html` s’ouvre directement depuis les fichiers locaux ; gardez son dossier **DocData/** à côté.

Choisissez English ou Français en haut pour lire le même sujet dans l’autre langue. L’arbre regroupe les pages liées ; le fil d’Ariane revient à leur parent. **Précédent/Suivant** suit un parcours conseillé. Les commandes Retour/Suivant du navigateur retracent votre navigation.

Le champ en haut et **Ctrl+K** recherchent dans le manuel. Les résultats peuvent ouvrir la section correspondante ; effacez les filtres de contenu et de langage de code si un sujet semble absent. **Ctrl+F** du navigateur cherche seulement dans la page. Les positions de lecture sont conservées pendant la session.

Survolez une image ou donnez-lui le focus pour zoomer, la déplacer ou l’agrandir dans cette fenêtre ; **Échap** la réduit. Les commandes tactiles restent visibles. Les schémas proposent aussi un agrandissement et une alternative textuelle. Dans un graphe interactif, utilisez la vue textuelle ou **Explorer le graphe** ; **Échap** rétablit le défilement normal de la page. Ces commandes d’illustration ne modifient pas votre projet.

**Mon espace** conserve favoris et notes personnelles localement si le stockage du navigateur l’autorise. Exportez-les pour en garder une copie, surtout si le stockage est indisponible. **Imprimer le guide** ouvre le guide illustré complet ; **Ctrl+P** du navigateur imprime la page courante.

## Des médias sources à la vidéo finale {#workflow}

```diagram
{"type":"flow","title":"Un parcours de montage","description":"Importez les médias, assemblez les clips, traitez l’image et le son, puis générez un fichier de livraison distinct. Enregistrer le projet conserve le montage ; exporter crée la vidéo.","nodes":[{"id":"node-0","label":"Import / Source","x":20,"y":65,"width":155},{"id":"node-1","label":"Timeline / clips","x":240,"y":65,"width":160},{"id":"node-2","label":"Effets / graphes / audio","x":465,"y":65,"width":175},{"id":"node-3","label":"Export / livraison","x":705,"y":65,"width":175}],"edges":[{"from":"node-0","to":"node-1"},{"from":"node-1","to":"node-2"},{"from":"node-2","to":"node-3"}]}
```

[Réaliser votre premier montage](doc:quickstart#usage) · [Choisir un profil d’accès MCP local](doc:mcp#permissions)

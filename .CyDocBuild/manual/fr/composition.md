---
id: composition
title: Vue de composition et comparaison
description: Inspectez l’image finale sans modifier l’échelle des clips.
section: Guide utilisateur
parent: welcome
previous: welcome#start
next: layers
order: 8
sourceRevision: 4
---

Inspectez l’image finale sans modifier l’échelle des clips.

## Examiner et comparer l’image finale {#usage}

La molette zoome autour du pointeur. Fit cadre l’image, 1:1 affiche ses pixels et le menu propose 25–1600 %. Ctrl+0 cadre, Ctrl+1 passe à 100 %, Ctrl avec plus/moins zoome. H sur l’image choisit Main ; glisser du milieu, Espace-glisser, Maj+molette, défilement horizontal et glisser dans la marge déplacent la vue. La minicarte indique et déplace la région visible.

Le rendu d’aperçu suit le zoom jusqu’à la résolution de séquence. Au-delà de 200 %, l’affichage net des pixels facilite l’inspection. Le zoom de vue est une navigation : utilisez Scale dans les propriétés du clip pour redimensionner son contenu. Les guides montrent zones sûres, tiers, centre et format cible.

```steps
{"items": [{"title": "Étape 1", "body": "Snapshot mémorise l’image A. Activez A/B et déplacez la séparation pour comparer à l’image B actuelle. Un instantané est une référence, pas un nouveau clip."}, {"title": "Étape 2", "body": "Le clic droit exporte l’image courante en PNG ou EXR half. Copy Image (Ctrl+Maj+C) place une image à la résolution de séquence dans le presse-papiers Windows."}, {"title": "Étape 3", "body": "Pour l’étalonnage, utilisez aussi avant/après et référence dans Color Grading. Interprétez les valeurs HDR en tenant compte des limites de précision et de scopes."}]}
```


## Choisir le bon graphe {#graphs}

Avant d’ajouter des nœuds, identifiez le signal et la cible. Une capture montre le véritable éditeur ; les schémas du manuel expliquent le chemin du signal.

| Graphe | Entrée et sortie | À utiliser pour |
| --- | --- | --- |
| [Layer Graph](doc:layers) | Surfaces de plusieurs pistes → composition finale | Mélanger des couches et créer des branches de corrections |
| [Track Graph](doc:track-graphs) | Image d’une piste → surface de cette piste | Traiter toute une piste avant son mélange |
| [Shader Graph / HLSL](doc:shaders) | Entrées d’image et paramètres → image traitée | Définir le fonctionnement d’un effet |
| [DSP Graph](doc:dsp) | Audio stéréo → audio stéréo | Router les processeurs audio d’un canal |

Choisissez d’abord le clip, la piste ou le canal. Reliez la sortie, comparez avec le bypass et appliquez les brouillons qui le nécessitent. Les graphes d’image et les graphes audio ne sont pas interchangeables.

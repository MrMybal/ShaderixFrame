---
id: examples
title: Exemples et exercices
description: Explorez chaque fonction avec les exemples et médias reproductibles fournis.
section: Guide utilisateur
parent: quickstart
previous: quickstart#usage
next:
order: 35
sourceRevision: 4
---

Explorez chaque fonction avec les exemples et médias reproductibles fournis.

## Choisir un exemple selon votre objectif {#usage}

| Fichier dans examples/ | Exercice |
| --- | --- |
| FirstLight.sframe | Lire titre/lumière procédurale et audio original |
| CutStudy.sframe | Rogner des clips liés, comparer ripple et vide conservé |
| GraphStudy.sframe | Changer et animer la désaturation |
| LayerGraphStudy.sframe | Suivre branches chaudes/froides et leur mélange animé |
| MotionStudy.sframe | Changer ancre de widget et taille de titre |
| ClipStudy.sframe | Modifier la timeline imbriquée puis appliquer |
| GradingStudy.sframe | Désactiver chaque correction et comparer les scopes |
| DspStudy.sframe / ParallelEQ.json | Inspecter les branches EQ et la somme stéréo |
| MixerStudy.sframe | Suivre bus/envois et fins d’effets |
| PrecisionStudy.sframe | Exporter une image flottante avec valeurs HDR |
| TransitionStudy.sframe | Ajuster chevauchement et durée |
| MaskStudy.sframe / VfxStudy.sframe | Inspecter guides de masque et effets |

Enregistrez une copie avant de modifier un exemple. Certaines scènes ont des fondus : placez la tête vers quatre secondes pour une image représentative. La bande-son fournie est générée pour la démonstration ; conservez son fichier relatif avec les projets si vous déplacez le dossier.


## Pratiquer sans repartir de zéro {#practice}

1. Ouvrez **CutStudy.sframe**, enregistrez une copie et modifiez une coupe. Comparez un rognage qui ferme l’intervalle et un rognage qui garde le vide ; annulez entre les deux. **Résultat attendu :** vous reconnaissez le déplacement des clips situés après la coupe. Voir [le montage](doc:editing#usage).
2. Ouvrez **GraphStudy.sframe** ou **DspStudy.sframe**, enregistrez une copie et suivez l’entrée jusqu’à la sortie. Changez un seul paramètre puis comparez le bypass ; appliquez le brouillon DSP. **Résultat attendu :** vous identifiez la branche responsable du changement d’image ou de son. Voir [le choix du graphe](doc:composition#graphs).
3. Exportez un court intervalle depuis votre copie. **Résultat attendu :** un fichier distinct reproduit votre modification ; le projet d’exemple original reste disponible pour recommencer. Voir [l’export](doc:export#usage).

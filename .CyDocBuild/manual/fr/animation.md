---
id: animation
title: Clés, courbes et automation
description: Animez les paramètres de clips, graphes, widgets, canaux et effets.
section: Guide utilisateur
parent: timeline
previous: titles
next: masks
order: 14
sourceRevision: 4
---

Animez les paramètres de clips, graphes, widgets, canaux et effets.

## Animer un paramètre et modifier sa courbe {#usage}

```steps
{"items": [{"title": "Étape 1", "body": "Sélectionnez le clip ou nœud, placez la tête et réglez un paramètre. Son bouton K écrit une clé à cet instant. Déplacez la tête, changez la valeur puis ajoutez une autre clé."}, {"title": "Étape 2", "body": "Le clic droit sur K révèle une ligne d’automation quand disponible. Double-cliquez la ligne pour ajouter un point, glissez pour le déplacer et cliquez droit pour le supprimer."}, {"title": "Étape 3", "body": "Ouvrez Animation pour plusieurs courbes. Choisissez les courbes visibles, chacune avec sa plage de valeurs. Le clic ou rectangle sélectionne ; Ctrl/Maj étend."}, {"title": "Étape 4", "body": "Glissez sur la grille d’images (Alt pour libérer). Double-clic ajoute, Suppr retire, Ctrl+C/V copie/colle relativement à la tête et Alt-glisser sur un segment le courbe."}, {"title": "Étape 5", "body": "Choisissez interpolation Linear, Smooth, Step ou CyDAW. La molette zoome le temps, Maj+molette ou glisser du milieu déplace, F cadre et K ajoute à la tête. Vérifiez en lecture."}]}
```

```callout
{"type": "note", "title": "Remarque", "body": "Les clés de clip suivent ses déplacements. Les automations de canal, bus et master restent en temps de séquence quand les clips bougent. Modifier un bouton audio déjà animé écrit une clé à la tête. Identifiez le propriétaire de la courbe avant de déplacer un montage."}
```

[Animer les paramètres DSP](doc:dsp)

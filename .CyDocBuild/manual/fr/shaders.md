---
id: shaders
title: Shader Graph et HLSL
description: Créez des effets d’image avec les nœuds Shaderixel ou du code shader.
section: Guide utilisateur
parent: composition
previous: track-graphs
next: library
order: 12
sourceRevision: 4
---

Créez des effets d’image avec les nœuds Shaderixel ou du code shader.

## Construire un effet d’image et le compiler {#usage}

```image
{"id": "shaders-image-1", "src": "assets/shader-graph.png", "alt": "Entrée image, désaturation, paramètre animé et sortie.", "controls": "minimal"}
```
Entrée image, désaturation, paramètre animé et sortie.

```steps
{"items": [{"title": "Sélectionner la cible de l’effet", "body": "Sélectionnez le clip vidéo ou nœud à éditer puis ouvrez Shader Graph. Ajoutez des nœuds du catalogue ou importez un JSON Shaderixel compatible.", "result": "Le clip ou nœud shader voulu est la cible d’édition.", "troubleshooting": "Un shader d’un autre clip ne modifiera pas l’image sélectionnée."}, {"title": "Relier le chemin de traitement d’image", "body": "Reliez les ports typés depuis l’entrée image jusqu’à la sortie en passant par les traitements. Sélectionnez un nœud pour ses paramètres ; Fit All, molette et glisser du milieu assurent la navigation.", "result": "L’entrée d’image atteint la sortie par des ports compatibles.", "troubleshooting": "Corrigez les erreurs de type de port avant compilation."}, {"title": "Exposer une valeur et compiler", "body": "Les nœuds paramètres exposent les valeurs à animer. Compilez/appliquez et contrôlez la composition. Les erreurs de validation et de compilation signalent ports incompatibles ou code invalide.", "result": "La compilation réussit et la composition montre l’effet.", "troubleshooting": "Lisez la première erreur ; vérifiez les identifiants de paramètres et la connexion de sortie."}, {"title": "Modifier une petite partie du HLSL", "body": "HLSL permet l’édition textuelle. Partez d’un effet de bibliothèque fonctionnel, changez une petite partie, compilez et comparez. Code et réglages sont copiés dans le projet.", "result": "L’effet modifié compile et change l’image voulue.", "troubleshooting": "Repartez d’un effet de bibliothèque fonctionnel si le contrat est incertain ; voir [l’interface HLSL](doc:reference-hlsl)."}]}
```

Le chemin HLSL natif prend en charge jusqu’à quatre entrées, plusieurs passes et l’historique d’images pour les effets ordinaires. Uniformes, déclarations et métadonnées suivent le contrat d’effet : reprenez les déclarations des shaders fournis. Les transitions utilisent un contrat distinct à deux images/progression et restent monopasse. Un shader valide ailleurs peut demander une adaptation.

[Contrats d’effets et de plugins](doc:plugins)

## Un shader de teinte minimal {#a-minimal-tint-shader}

Utilisez ce code pour remplacer un effet vidéo ordinaire dans HLSL, puis compilez. Les métadonnées créent un contrôle couleur et un mélange 0–1. InputUV(0, ctx.uv) lit l’entrée originale de cet effet ; l’alpha est conservé.

```hlsl
//@param tint color 1 0.7 0.3 1 "Teinte"
//@param mixAmount float 0.5 0 1 "Melange"
float4 Effect(EffectContext ctx) {
    float4 c = InputUV(0, ctx.uv);
    c.rgb = lerp(c.rgb, c.rgb * tint.rgb, mixAmount);
    return c;
}
```

EffectContext fournit px, uv, size, texel, pass, time, localTime, deltaTime, frame et sourceSize. time est le temps de séquence et localTime le temps source mappé. InputUV utilise des coordonnées normalisées, Input des pixels. L’entrée 1 peut lire les calques inférieurs. //@passes N déclare 1–8 passes ; Prev/PrevUV lit la passe précédente. History/HistoryUV et HasHistory() accèdent à l’image précédente après la pile du clip. Une recherche temporelle ou modification réinitialise l’historique.

Les métadonnées suivent //@param nom type defauts min max "Libelle". color prend quatre valeurs et un libellé ; bool une valeur et un libellé. Les composantes vectorielles se nomment nom.0 à nom.3 pour animation/MCP. Les noms doivent être des identifiants HLSL valides ; l’hôte accepte jusqu’à 64 paramètres par effet shader.

---
id: dsp
title: Éditeur graphique DSP
description: Construisez un traitement stéréo avec validation et rendu de graphes CyDAW v2.
section: Guide utilisateur
parent: mixer
previous: devices
next: loudness
order: 26
sourceRevision: 4
---

Construisez un traitement stéréo avec validation et rendu de graphes CyDAW v2.

## Construire et appliquer un graphe stéréo {#usage}

```image
{"id": "dsp-image-1", "src": "assets/audio-dsp.png", "alt": "Graphe EQ parallèle : séparation, deux égaliseurs, somme stéréo et sortie.", "controls": "minimal"}
```
Graphe EQ parallèle : séparation, deux égaliseurs, somme stéréo et sortie.

```steps
{"items": [{"title": "Choisir le canal et l’instance de graphe", "body": "Ouvrez DspStudy.sframe puis DSP Graph. Choisissez canal et instance. New Graph prépare un brouillon ; une instance existante charge son graphe embarqué.", "result": "L’instance voulue ou un nouveau brouillon apparaît dans le canevas.", "troubleshooting": "Modifier un autre canal ne change pas le son écouté."}, {"title": "Construire le chemin stéréo", "body": "Add DSP recherche et ajoute des processeurs. Branchez les ports stéréo de STEREO INPUT aux traitements puis STEREO OUTPUT. Arrange et Fit All organisent le canevas.", "result": "Entrée et sortie sont reliées par des ports stéréo compatibles.", "troubleshooting": "Vérifiez la connexion de sortie et l’absence de cycle de retour."}, {"title": "Équilibrer les branches parallèles", "body": "Pour un EQ parallèle, alimentez deux EQ depuis l’entrée, branchez-les à une somme stéréo puis à la sortie. Réglez les branches pour éviter écrêtage ou doublement involontaire.", "result": "Les deux branches EQ atteignent la somme sans hausse de niveau involontaire.", "troubleshooting": "Réduisez leur gain et comparez le bypass si le signal combiné est trop fort."}, {"title": "Compiler et appliquer le brouillon", "body": "Sélectionnez un nœud pour ses paramètres ; exposez/animez les valeurs utiles. Compile and Apply valide et applique en une modification annulable. Un nouveau graphe s’insère dans la chaîne du canal.", "result": "La validation réussit et le graphe devient une modification annulable de la chaîne du canal.", "troubleshooting": "Un brouillon non appliqué ne change pas la lecture. Corrigez l’erreur de validation avant application."}, {"title": "Écouter et enregistrer", "body": "Écoutez puis comparez au bypass. Enregistrez pour conserver topologie et automation. ParallelEQ.json sert d’exemple d’échange compatible.", "result": "Le bypass change le son et le projet enregistré conserve le graphe à sa réouverture.", "troubleshooting": "Revérifiez routage du canal et sortie si le bypass ne change rien."}]}
```

```callout
{"type": "note", "title": "Remarque", "body": "Le canevas DSP est un brouillon jusqu’à application. La molette zoome, le milieu déplace, Tab/double-clic ajoute un DSP et Suppr retire les nœuds. Le signal est audio stéréo, pas une surface vidéo. Les boucles de rétroaction ne constituent pas une manière prise en charge de créer un délai."}
```

## Suivre les deux branches EQ {#parallel-eq}

Cette illustration du routage ne traite aucun son et ne modifie pas le projet. Ouvrez la **vue textuelle** pour suivre chaque connexion ; **Explorer le graphe** active zoom et déplacement. **Échap** rend le défilement à la page.

```graph
{"id": "dsp-parallel-eq", "title": "EQ parallèle", "controls": "minimal", "nodes": [{"id": "input", "title": "Entrée stéréo", "description": "Le même signal alimente les deux branches.", "x": 0, "y": 140, "inputs": [], "outputs": [{"id": "out", "label": "Stéréo", "type": "data"}], "link": "doc:devices#usage"}, {"id": "eq-a", "title": "EQ A", "description": "Première correction ; ajuster le gain de branche.", "x": 300, "y": 0, "inputs": [{"id": "in", "label": "Stéréo", "type": "data"}], "outputs": [{"id": "out", "label": "Stéréo", "type": "data"}], "link": "doc:dsp#usage"}, {"id": "eq-b", "title": "EQ B", "description": "Seconde correction du même signal source.", "x": 300, "y": 280, "inputs": [{"id": "in", "label": "Stéréo", "type": "data"}], "outputs": [{"id": "out", "label": "Stéréo", "type": "data"}], "link": "doc:dsp#usage"}, {"id": "sum", "title": "Somme stéréo", "description": "Additionne les branches ; surveiller le niveau combiné.", "x": 600, "y": 140, "inputs": [{"id": "a", "label": "Branche A", "type": "data"}, {"id": "b", "label": "Branche B", "type": "data"}], "outputs": [{"id": "out", "label": "Stéréo", "type": "data"}], "link": "doc:mixer#usage"}, {"id": "output", "title": "Sortie stéréo", "description": "Signal traité renvoyé à la chaîne du canal.", "x": 900, "y": 140, "inputs": [{"id": "in", "label": "Stéréo", "type": "data"}], "outputs": [], "link": "doc:loudness#usage"}], "links": [{"from": ["input", "out"], "to": ["eq-a", "in"]}, {"from": ["input", "out"], "to": ["eq-b", "in"]}, {"from": ["eq-a", "out"], "to": ["sum", "a"]}, {"from": ["eq-b", "out"], "to": ["sum", "b"]}, {"from": ["sum", "out"], "to": ["output", "in"]}]}
```

```diagram
{"type": "flow", "title": "Résumé du routage parallèle", "description": "Les deux EQ reçoivent la même entrée. Leurs sorties sont additionnées avant la sortie stéréo.", "nodes": [{"id": "input", "label": "Entrée stéréo", "x": 0, "y": 140, "width": 180}, {"id": "eq-a", "label": "EQ A", "x": 300, "y": 0, "width": 180}, {"id": "eq-b", "label": "EQ B", "x": 300, "y": 280, "width": 180}, {"id": "sum", "label": "Somme stéréo", "x": 600, "y": 140, "width": 180}, {"id": "output", "label": "Sortie stéréo", "x": 900, "y": 140, "width": 180}], "edges": [{"from": "input", "to": "eq-a"}, {"from": "input", "to": "eq-b"}, {"from": "eq-a", "to": "sum"}, {"from": "eq-b", "to": "sum"}, {"from": "sum", "to": "output"}]}
```

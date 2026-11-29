---
id: troubleshooting
title: Dépannage et limites actuelles
description: Vérifiez les causes usuelles avant de refaire un montage ou d’abandonner votre travail.
section: Guide utilisateur
parent: welcome
previous: welcome#start
next:
order: 36
sourceRevision: 5
---

Partez du symptôme observé. Enregistrez une copie du projet avant vos essais ; utilisez **Annuler**, [l’historique ou la récupération](doc:recovery) si un contrôle modifie le montage.

## Trouver le contrôle adapté {#usage}

| Symptôme | Premier contrôle | Signe de réussite |
| --- | --- | --- |
| Aperçu noir ou médias absents | [Image et fichiers sources](doc:troubleshooting#preview) | L’image attendue apparaît |
| Pas de son | [Sortie audio et routage](doc:troubleshooting#audio) | Les vumètres réagissent et la lecture est audible |
| Modification de graphe sans effet | [Cible, sortie et brouillon](doc:troubleshooting#graphs) | Le bypass change l’image ou le son attendu |
| Aperçu lent | Activer les [proxies](doc:media), réduire les effets lourds ou appuyer sur Entrée pour le cache | La lecture s’améliore ; l’export utilise toujours les originaux |
| Raccourcis inattendus ou panneaux absents | Activer le panneau voulu ; utiliser **View > Reset This Workspace** si nécessaire | Le panneau est visible et répond |
| Plugin en échec | Vérifier x64, worker, chemin/version et [contrat pris en charge](doc:plugins) | Le worker charge et l’effet traite le signal |
| Export différent du montage actuel | [Intervalle et état au lancement](doc:troubleshooting#delivery) | Un nouveau travail contient le montage voulu |
| Manuel ou illustration absent | [Restaurer le lecteur complet](doc:troubleshooting#manual) | Texte et illustrations s’ouvrent localement |

## L’aperçu est noir ou un média manque {#preview}

1. Placez la tête dans un clip visible, au-delà de son fondu ; dans un exemple fourni, essayez vers quatre secondes. Vérifiez visibilité de piste, opacité et durée du clip.
2. Si le média est absent, utilisez **File > Relink Missing Media** et sélectionnez son nouveau dossier. Vérifiez réellement l’image et le son si des noms de fichiers se répètent.
3. Vérifiez la connexion de sortie du [graphe de couches ou de piste](doc:composition#graphs). Pour un clip imbriqué, appliquez son brouillon au conteneur.

**Résultat attendu :** la bonne image apparaît à la tête de lecture. Si elle reste noire, conservez l’erreur exacte de décodage ou de graphe. Sous Windows, `--warp` aide à isoler un problème GPU en utilisant D3D11 logiciel ; il est plus lent que le rendu matériel.

## La lecture ne produit aucun son {#audio}

1. Choisissez le périphérique voulu dans **Sequence > Sound Output** et lisez les erreurs de périphérique dans la barre d’état.
2. Vérifiez muet, solo, gain du clip et de la piste, ainsi que la présence d’un flux sonore dans le média.
3. Suivez le signal dans le [mixeur](doc:mixer) jusqu’au master. Bypassez un appareil suspect et relevez une éventuelle erreur de worker.

**Résultat attendu :** les vumètres réagissent et la sortie choisie joue le son. Si les vumètres bougent sans son audible, vérifiez de nouveau le périphérique de sortie et le volume système.

## Une modification de graphe ne change pas le résultat {#graphs}

Vérifiez le [graphe et le type de signal](doc:composition#graphs) concernés. Sélectionnez le bon clip, la bonne piste, le bon canal et la bonne instance. Suivez chaque branche jusqu’à la sortie et désactivez le bypass. Dans **DSP Graph**, **Compile and Apply** valide le brouillon ; dans un clip imbriqué, utilisez **Apply to Container**.

**Résultat attendu :** la comparaison avec le bypass change l’image ou le son voulu. Corrigez une erreur de validation avant d’appliquer le graphe. Un schéma du manuel explique le routage ; modifier sa vue ne change pas l’application.

## L’export contient un ancien montage ou le mauvais intervalle {#delivery}

Vérifiez **Work Area Only**, l’intervalle et la destination dans [Exports](doc:export). Appliquez les brouillons imbriqués et lancez un **nouveau** travail après modification : les travaux existants conservent l’état au lancement. Gardez les médias sources accessibles et inchangés jusqu’à la fin.

**Résultat attendu :** le fichier terminé contient les bonnes premières et dernières images, l’image, le son et leur synchronisation. Vérifiez-le dans un lecteur, pas seulement dans l’éditeur.

## Le manuel ou une illustration ne s’ouvre pas {#manual}

Extrayez ou restaurez le dossier **Documentation/** complet depuis le paquet de l’application. Ouvrez **Documentation.html** à côté de **DocData/** ; copier seulement le HTML ne suffit pas. Rouvrez le fichier d’entrée et retrouvez le sujet dans l’arbre ou la recherche.

**Résultat attendu :** nom de l’application, navigation, texte et illustrations apparaissent sans serveur. Si seuls les favoris ou notes manquent, utilisez le même navigateur et le même emplacement du manuel ; le stockage peut être indisponible. Exportez vos notes depuis **Mon espace** avant de fermer une session temporaire.

## Limites actuelles et signalement d’un problème {#limits}

L’application vise Windows x64 et Linux x64 natif expérimental (Vulkan, glibc 2.39+). Le son est stéréo, le décodage/encodage vidéo reste en 8 bits et la composition interne utilise RGBA16F. Les scopes évaluent un affichage SDR et l’hébergement OFX couvre un sous-ensemble. Une chaîne complète OCIO/ACES/écran HDR n’est pas fournie. Les contrôles avancés de timeline et de courbes conservent leurs interactions propres à l’application.

Si le problème persiste, relevez la version, le panneau concerné, l’erreur exacte, une reproduction courte et le résultat attendu. Pour le lecteur d’aide, ajoutez le navigateur et sa version ainsi que le caractère local ou en ligne de la copie. Relisez les captures et chemins de projets partagés avant de signaler le problème par le canal habituel de l’application.

# Diep.io — état réel du projet

Dernière mise à jour : 2026-11-29

## Cible et format
- NumWorks N0120, écran 320×240, Epsilon 26.4.x.
- Portage en C natif avec l'API EADK (src/main.c) pour correspondre au format de projet attendu par Aelyx.
- Icône : src/icon.png.
- Branche isolée : diep-io-numworks ; la branche Brawl Stars n'est pas remplacée.
- ZIP à importer : racine contenant src/main.c, src/icon.png et Makefile.

## Intégré dans le code
- Menu avec sélection FFA, 2 Teams, 4 Teams, Domination, Maze et Sandbox.
- Arène 1200×1200 avec caméra et grille.
- 12 bots, plusieurs comportements simples, tirs, équipes et réapparition.
- Carrés, triangles, pentagones, polygones verts et Alpha Pentagon avec PV et XP.
- Progression XP/niveaux jusqu'à 45, points de statistiques et huit améliorations.
- Écran de choix de classe aux niveaux 15, 30 et 45 ; classes provisoires Twin, Sniper, Machine Gun, Triple Shot, Destroyer, Overseer et Trapper.
- HUD, mini-carte simplifiée, barres PV/XP, panneau de statistiques, classement indicatif, pause et écran de mort.

## À valider
- Compilation Aelyx et production d'un vrai .nwa.
- Compilation GitHub Actions avec le nouveau Makefile C.
- Installation et test sur une NumWorks N0120.
- Fluidité, consommation mémoire et stabilité sur calculatrice.

## Pas encore complet
- Règles réelles des modes 2 Teams, 4 Teams, Domination, Tag, Maze et Sandbox.
- Arbre complet des classes et toutes les branches avancées.
- Drones, mines, pièges, tourelles et capacités de classe spécifiques.
- Boss, Crashers et événements de carte.
- Classement Top 10 réel, pseudo et paramètres.
- Réapparition fidèle avec sauvegarde complète de la progression.
- Optimisations de rendu et tests de performance.

Ne pas annoncer la compilation ou les tests matériels comme réussis avant d'avoir observé leurs résultats.

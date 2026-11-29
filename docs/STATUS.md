# Diep.io — état réel du projet

Dernière mise à jour : 2026-11-29

## Cible
- NumWorks N0120, écran 320×240, Epsilon 26.4.x
- C++ natif / EADK, export NWA via nwlink
- Projet séparé sur la branche `diep-io-numworks` ; la branche Brawl Stars n'est pas remplacée.

## Jalon 1 — prototype d'arène

| Fonction | État |
|---|---|
| Application renommée Diep.io | Intégré, compilation à vérifier |
| Arène top-down avec caméra qui suit le tank | Intégré |
| Grille et monde plus grand que l'écran | Intégré |
| Tank joueur et canons vectoriels | Intégré |
| Tirs et collisions | Intégré |
| Carrés, triangles, pentagones avec PV et XP | Intégré |
| 8 bots de base, déplacement et tirs | Intégré |
| XP, niveaux et points de statistiques | Intégré |
| 8 statistiques améliorables au clavier 1–8 | Intégré |
| HUD : PV, XP, niveau, score, statistiques | Intégré |
| Pause et écran de mort / réapparition | Intégré |
| Compilation NWA | NON VALIDÉE |
| Test sur émulateur ou N0120 physique | NON FAIT |

## Pas encore implémenté
- Modes 2 Teams, 4 Teams, Domination, Tag, Maze et Sandbox (seul le socle FFA existe).
- Arbre complet des classes et choix d'évolution aux niveaux 15, 30 et 45.
- Classes avancées, drones, mines, pièges, tourelles et capacités spécifiques.
- Boss, Crashers, polygones verts rares et Alpha Pentagon.
- Vraie minimap et classement Top 10 basé sur les scores.
- Sauvegarde persistante, pseudo, paramètres et sons.
- Réapparition fidèle avec conservation du niveau.

## Contrôles actuels
- Flèches : déplacement et direction de tir (8 directions non simultanées).
- OK : tir (tir automatique activé par défaut).
- SHIFT : bascule du tir automatique (à vérifier et corriger si le maintien provoque plusieurs bascules).
- 1 à 8 : investir les points dans les statistiques.
- BACK : pause / retour.

Ne jamais présenter le jeu comme terminé avant compilation réussie et test réel. Les fonctionnalités non implémentées restent explicitement listées.

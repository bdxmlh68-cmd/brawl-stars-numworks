# Diep.io — NumWorks N0120

Portage indépendant en C natif avec EADK, ciblant l'écran 320×240 de la NumWorks N0120 et Epsilon 26.4.x.

## Version actuelle

Le point d'entrée est `src/main.c`. Le jeu est écrit en C et utilise des tableaux de taille fixe : aucune allocation dynamique pendant la partie. Le rendu est réalisé directement avec l'API EADK.

### Fonctionnalités implémentées

- Arène 1800×1800 avec caméra centrée sur le tank et grille.
- Six modes sélectionnables : FFA, 2 Teams, 4 Teams, Domination, Maze et Sandbox.
- Tank contrôlable, inertie de déplacement, tir automatique activable et tir manuel.
- Neuf classes : Tank, Twin, Sniper, Machine Gun, Flank Guard, Triple Shot, Destroyer, Overseer et Octo Tank.
- Évolutions proposées aux niveaux 15, 30 et 45.
- Huit statistiques améliorables avec les touches 1 à 8.
- Projectiles avec vitesse, dégâts, durée de vie et pénétration.
- Quatorze bots avec profils de comportement, niveaux allant des débutants aux élites, ciblage des adversaires, combats entre bots et réapparition.
- IA capable de poursuivre, reculer, contourner et changer de cible selon la distance.
- Projectiles des bots capables de toucher le joueur et les autres tanks ennemis.
- Bots capables de détruire les formes pour gagner de l'expérience et progresser en niveau.
- Classe Overseer équipée de quatre drones autonomes qui poursuivent les ennemis et tirent automatiquement.
- Carrés, triangles, pentagones et Alpha Pentagon destructibles.
- Labyrinthe avec murs fixes, ouvertures et collisions pour les tanks et projectiles.
- Domination avec capture contestée par les quatre équipes, changement de propriétaire et gain d'expérience pour l'équipe qui contrôle le point.
- XP, score, progression jusqu'au niveau 45, points de statistiques et choix de classe.
- Dégâts au contact, recul, points de vie, régénération, invulnérabilité temporaire.
- Mini-carte, HUD, barres de vie/XP, écran pause et écran de fin.

### Contrôles

- Flèches : déplacement du tank et direction de tir.
- OK : tir manuel.
- SHIFT : activer/désactiver le tir automatique.
- 1 à 8 : améliorer les huit statistiques lorsqu'un point est disponible.
- BACK : pause ; depuis la pause, retour au menu.

### Compilation

Le Makefile produit `target/diep-io.nwa` avec ARM GNU et nwlink :

```sh
make
make clean
```

La compilation GitHub Actions et le test sur calculatrice doivent être vérifiés après chaque évolution.

## Limites connues

Cette version est un jeu indépendant inspiré des mécaniques d'arène de Diep.io, pas une reproduction complète du jeu officiel. Le mode Domination reste simplifié et l'équilibrage des équipes doit encore être affiné. Les bots disposent maintenant d'une IA de combat et peuvent s'affronter, mais leur comportement n'égale pas encore celui des joueurs en ligne. Les drones autonomes, pièges, boss, dominators avancés, arbre de classes complet, sauvegarde persistante et équilibrage approfondi restent à développer. Le comportement et les performances doivent encore être validés sur émulateur et sur une N0120 réelle.

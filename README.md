# Diep.io — NumWorks N0120

Portage indépendant en C natif avec EADK, ciblant l'écran 320×240 de la NumWorks N0120 et Epsilon 26.4.x.

## Version actuelle

Le point d'entrée est `src/main.c`. Le jeu est écrit en C et utilise des tableaux de taille fixe : aucune allocation dynamique pendant la partie. Le rendu est réalisé directement avec l'API EADK.

### Fonctionnalités implémentées

- Arène 1800×1800 avec caméra centrée sur le tank et grille.
- Huit modes sélectionnables : FFA, 2 Teams, 4 Teams, Domination, Maze, Sandbox, Boss Rush et Hardcore.
- Tank contrôlable, inertie de déplacement, tir automatique activable et tir manuel.
- Vingt-quatre classes : Tank, Twin, Sniper, Machine Gun, Flank Guard, Triple Shot, Destroyer, Overseer, Octo Tank, Quad Tank, Assassin, Hunter, Gunner, Booster, Fighter, Penta Shot, Triplet, Annihilator, Trapper, Overlord, Necromancer, Factory, Predator et Streamliner.
- Évolutions proposées aux niveaux 15, 30 et 45.
- Huit statistiques améliorables avec les touches 1 à 8.
- Projectiles avec vitesse, dégâts, durée de vie et pénétration.
- Quatorze bots avec profils de comportement, niveaux allant des débutants aux élites, ciblage des adversaires, combats entre bots et réapparition.
- IA capable de poursuivre, reculer, contourner et changer de cible selon la distance.
- Projectiles des bots capables de toucher le joueur et les autres tanks ennemis.
- Bots capables de détruire les formes pour gagner de l'expérience et progresser en niveau.
- Famille Overseer / Overlord / Necromancer / Factory équipée de quatre drones autonomes de poursuite et de tir.
- Trapper capable de déposer des mines/pièges temporaires qui blessent les tanks ennemis.
- Boss périodique avec barre de vie, poursuite du joueur et salves évolutives en plusieurs phases ; apparition accélérée en Boss Rush.\n- Mode Hardcore avec bots plus résistants et niveaux renforcés.
- Classement en direct des cinq meilleurs scores accessible depuis la pause.
- Écran de fin enrichi : éliminations, boss vaincus, formes détruites, tirs et dégâts infligés.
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

Cette version est un jeu indépendant inspiré des mécaniques d'arène de Diep.io, pas une reproduction complète du jeu officiel. Le mode Domination reste simplifié et l'équilibrage des équipes doit encore être affiné. Les bots disposent maintenant d'une IA de combat et peuvent s'affronter, mais leur comportement n'égale pas encore celui des joueurs en ligne. Les boss, pièges et branches de classes disposent désormais d’une première implémentation jouable, mais leurs comportements restent simplifiés : les variantes Overlord/Necromancer/Factory partagent encore une base de drones, il n’y a pas encore de vraie usine à minions ni de possession de formes par le Necromancer. Les Dominators avancés, la sauvegarde persistante, un classement conservé entre les parties et l’équilibrage approfondi restent à développer. Le comportement et les performances doivent encore être validés sur émulateur et sur une N0120 réelle.

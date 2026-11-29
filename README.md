# Diep.io — NumWorks N0120

Portage indépendant en C natif avec EADK, destiné à la NumWorks N0120 (écran 320×240, Epsilon 26.4.x).

## Projet Aelyx

Le point d'entrée est src/main.c. Le projet utilise directement l'API C eadk.h et contient une icône dans src/icon.png. Le ZIP doit conserver cette structure :

    project/
    ├── src/
    │   ├── main.c
    │   └── icon.png
    └── Makefile

Le Makefile produit target/diep-io.nwa avec ARM GNU et nwlink. Aelyx doit fournir les en-têtes EADK et la toolchain compatibles ; la compilation via Aelyx reste à valider.

## Fonctionnalités présentes dans cette version

- Arène 1200×1200 avec caméra de suivi et grille.
- Menu de sélection de mode : FFA, 2 Teams, 4 Teams, Domination, Maze et Sandbox.
- 12 bots avec profils de déplacement distincts, tirs, équipes et réapparition.
- Polygones destructibles : carrés, triangles, pentagones, polygones verts et Alpha Pentagon.
- XP, progression jusqu'au niveau 45, points de statistiques et écran de choix de classe aux niveaux 15, 30 et 45.
- Huit statistiques améliorables avec les touches 1 à 8.
- Classes de base et spécialisations provisoires : Twin, Sniper, Machine Gun, Triple Shot, Destroyer, Overseer et Trapper.
- HUD, barre de vie/XP, mini-carte, panneau de statistiques, classement indicatif, pause et réapparition.

## Contrôles

- Flèches : déplacement et direction de tir.
- OK : tir manuel.
- SHIFT : activer/désactiver le tir automatique.
- ALPHA : activer/désactiver la rotation visuelle (préparation).
- 1 à 8 : améliorer les statistiques.
- BACK : pause / retour.

## Limites connues

Cette version est une étape de développement, pas une reproduction complète du jeu original. Certains modes ne disposent pas encore de leurs règles dédiées ; l'arbre de classes est réduit ; les drones, pièges, dominators, boss, vrais classements et réglages persistants restent à développer. La mini-carte et le classement sont encore simplifiés. Le comportement doit être vérifié sur l'émulateur et sur une N0120.

## Compilation locale

    make
    make clean

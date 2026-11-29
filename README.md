# Arena Brawl — NumWorks N0120

Projet de jeu d'arène 2D natif C++/EADK pour NumWorks N0120 (320×240).

Le projet vise une expérience de combat d'arène inspirée des jeux de type Brawl, avec des mécaniques et des ressources graphiques originales. Il ne contient pas et ne doit pas intégrer de code ou d'assets extraits de Brawl Stars ou Null's Brawl.

## État actuel

La branche de développement active est **`null-brawl-foundation`**.

- Cahier des charges complet : [docs/NULL_BRAWL_SPEC.md](docs/NULL_BRAWL_SPEC.md)
- Plan de développement : [docs/IMPLEMENTATION_PLAN.md](docs/IMPLEMENTATION_PLAN.md)
- Premier prototype d'arène : menu, déplacement, tir, bots simples, PV, collisions avec obstacles fixes, pause et écran de résultat.
- Le prototype est une première tranche technique, pas encore le jeu complet.
- Compilation et test sur NumWorks physique : à confirmer avant toute distribution.

## Compilation

Prérequis :
- toolchain ARM GNU Embedded `arm-none-eabi-gcc/g++`
- Node.js / npm
- `nwlink` est appelé automatiquement par le Makefile

Commandes :

```sh
make
make run
make clean
```

Le fichier attendu est `target/arena-brawl.nwa`.

## Contrôles du prototype

- Flèches : déplacement et direction de visée
- OK : tir principal
- SHIFT : tir spécial provisoire
- BACK : pause ; OK reprend ; BACK retourne au lobby

## Règles de développement

- Garder le cahier des charges entier ; les étapes ne suppriment aucune fonctionnalité.
- Ne pas déclarer une fonction terminée si seul son écran existe.
- Garder des builds reproductibles et vérifier les limites mémoire.
- Ressources visuelles et code originaux ; pas d'extraction de client ou d'assets propriétaires.

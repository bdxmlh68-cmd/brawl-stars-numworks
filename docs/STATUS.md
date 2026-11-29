# État réel du projet

Dernière mise à jour : 2026-11-29

| Élément | Statut | Preuve / remarque |
|---|---|---|
| Cahier des charges exhaustif | TERMINÉ | docs/NULL_BRAWL_SPEC.md |
| Plan par jalons | TERMINÉ | docs/IMPLEMENTATION_PLAN.md |
| Branche isolée | TERMINÉ | null-brawl-foundation |
| Entrée C++ et Makefile | EN COURS | cible arena-brawl ; compilation à revalider après évolution |
| Prototype de combat | PARTIEL | Joueur, 12 bots actifs, respawn, 4 profils d'IA, tirs, PV, caisses, cubes, buissons furtifs, HUD, menu de modes et pause |
| Compilation .nwa | NON VALIDÉ | Aucun build réussi vérifié après les derniers changements |
| Test simulateur / N0120 physique | NON COMMENCÉ | Nécessite un NWA compilé puis un essai |
| Catalogue complet | NON COMMENCÉ | Aucun roster complet intégré |
| Quatre modes complets | NON COMMENCÉ | Le sélecteur existe, mais les règles de chaque mode restent à implémenter ; la boucle actuelle est encore un prototype de survie |
| Super/Gadgets par combattant | PARTIEL | Super provisoire à jauge et attaque renforcée ; gadgets et compétences propres non faits |
| IA multi-difficultés | PARTIEL | 4 profils avec comportements, précision, rythme et distances différents ; navigation avancée et stratégies de mode à faire |
| Skins, progression, Prix Starr, boutique, cadeaux, trophées | NON COMMENCÉ | À construire |
| Sauvegarde persistante et codes | NON COMMENCÉ | API de stockage à auditer |

## Modifications intégrées dans le dernier jalon

- Remplacement du prototype à 3 bots par 12 bots.
- Réapparition automatique des bots après élimination.
- Quatre profils d'IA avec différences de réaction, de précision, d'agressivité et de déplacement.
- Buissons furtifs : un combattant caché n'est plus visible depuis l'extérieur ; les combattants partageant le même buisson peuvent se repérer.
- Caisses destructibles et cubes de puissance ramassables.
- Jauge de Super, attaque renforcée, HUD et menu de sélection de mode.
- Le menu de modes est uniquement une navigation pour le moment : ne pas considérer les quatre modes comme implémentés.
- Les changements sont commités sur `null-brawl-foundation`. La compilation et le test matériel restent à faire.

## Blocages et vérifications à faire ensuite

1. Lancer le workflow de compilation sur la branche et corriger toutes les erreurs.
2. Confirmer le nom et la taille du NWA généré.
3. Vérifier les touches, la cadence et la mémoire sur simulateur / N0120.
4. Ajouter une détection d'appui unique pour les menus afin qu'une touche maintenue ne fasse pas défiler plusieurs choix.
5. Implémenter les vraies règles de chaque mode, puis les systèmes de roster, progression et sauvegarde.
6. Mesurer la mémoire et le temps de frame ; ne pas annoncer un FPS non mesuré.

Ne pas marquer une ligne TERMINÉE ET TESTÉE sans preuve concrète.

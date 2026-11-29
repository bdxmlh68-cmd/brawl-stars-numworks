# État réel du projet

Dernière mise à jour : 2026-11-29

| Élément | Statut | Preuve / remarque |
|---|---|---|
| Cahier des charges exhaustif | TERMINÉ | docs/NULL_BRAWL_SPEC.md |
| Plan par jalons | TERMINÉ | docs/IMPLEMENTATION_PLAN.md |
| Branche isolée | TERMINÉ | null-brawl-foundation |
| Entrée C++ et Makefile | EN COURS | cible renommée arena-brawl |
| Prototype de combat | PARTIEL | 1 joueur, 3 bots simples, tir, PV, obstacles fixes, pause/résultat |
| Compilation .nwa | NON VALIDÉ | aucun statut CI réussi associé au commit de départ du prototype |
| Test simulateur / N0120 physique | NON COMMENCÉ | nécessite une compilation et un essai |
| Catalogue complet | NON COMMENCÉ | aucune liste de roster intégrée à ce stade |
| Quatre modes complets | NON COMMENCÉ | le prototype n'est pas encore un mode final |
| Super/Gadgets par combattant | NON COMMENCÉ | tir SHIFT provisoire uniquement |
| IA multi-difficultés | NON COMMENCÉ | bots de poursuite simples uniquement |
| Skins, progression, Prix Starr, boutique, cadeaux, trophées | NON COMMENCÉ | à construire |
| Sauvegarde persistante et codes | NON COMMENCÉ | API de stockage à auditer |

## Blocages et vérifications à faire ensuite

1. Lancer le workflow de compilation sur la branche et corriger toutes les erreurs.
2. Confirmer le nom et la taille du NWA généré.
3. Vérifier les touches, la cadence et la mémoire sur simulateur / N0120.
4. Corriger les contrôles par détection de front (appui unique) pour éviter qu'une touche maintenue déclenche plusieurs changements d'écran.
5. Remplacer le prototype par un moteur de jeu générique avant d'ajouter massivement du contenu.

Ne pas marquer une ligne TERMINÉE ET TESTÉE sans preuve concrète.

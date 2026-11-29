# Plan d'implémentation et critères d'acceptation

## Dépôt et branche de travail
- Dépôt : bdxmlh68-cmd/brawl-stars-numworks
- Branche de travail : null-brawl-foundation
- Ne pas modifier le dépôt distinct brawl-stars--numworks ni AgarIO-N120.
- Le dépôt de départ contient encore un exemple EADK de type jeu de tir spatial ; ce n'est pas encore le jeu demandé.

## Règles d'ingénierie
1. Inspecter le code, Makefile, headers EADK et workflow avant toute modification.
2. Garder une version compilable à chaque jalon.
3. Ne pas recopier le code ou les assets propriétaires de Brawl Stars/Null's Brawl ; produire des sprites et identités originales.
4. Ne jamais présenter un menu comme une mécanique terminée.
5. Pour chaque fonctionnalité, écrire un test ou une procédure de vérification et noter le statut réel.
6. Pas de fonctions vides, pas de TODO laissés dans le code livré, pas de valeurs mémoire supposées.
7. Pas d'allocations répétées dans la frame ; limites fixes vérifiées.
8. Mesurer la mémoire et le temps de frame ; si une limite est atteinte, utiliser un comportement de repli explicite.

## Jalons
### M0 — Audit et fondations
- Identifier les API EADK utilisables (affichage, clavier, temps, stockage).
- Confirmer la chaîne ARM/nwlink et le workflow CI.
- Documenter limites de stockage/RAM et format NWA.
- Remplacer progressivement le prototype spatial par une architecture de jeu propre.

### M1 — Vertical slice jouable
- Lobby minimal avec sélection de mode.
- Une arène de test, un personnage original contrôlable, au moins un bot actif.
- Déplacement, visée directionnelle, attaque, PV, dégâts, collisions, élimination, écran résultat, pause Back.
- Build NWA et contrôle sur cible/simulateur.

### M2 — Systèmes génériques
- Catalogue de données, niveaux, attaques distinctes, munitions, Super, Gadget, skins et animations.
- Objets de carte, caméra, visibilité des buissons, caisses destructibles.
- Sauvegarde versionnée et restauration.

### M3 — Modes
- Survivant, Razzia de Gemmes, Brawl Ball, Braquage, chacun avec objectifs, conditions de victoire, chrono et progression.

### M4 — IA
- Quatre difficultés distinctes, navigation et anti-blocage, objectifs, gestion des capacités, tests de parties prolongées.

### M5 — Métajeu
- Catalogue/roster extensible, lobby complet, skins, Prix Starr, boutique, cadeaux quotidiens, route des trophées, code de sauvegarde, options.

### M6 — Qualité et release
- Test des fonctionnalités, optimisation mémoire/FPS, stabilité, documentation, fichier NWA et rapport de limites.

## Statuts
Un statut doit être l'un de : NON COMMENCÉ, EN COURS, PARTIEL, TERMINÉ ET TESTÉ. Le statut TERMINÉ ET TESTÉ exige une preuve (test, build ou validation matérielle).
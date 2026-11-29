# Cahier des charges — Arena Brawlers N120

> Projet de jeu de combat d'arène 2D natif C++/EADK pour NumWorks N0120, écran 320×240, firmware Epsilon 26.4.x.
>
> Ce projet vise une expérience de fan-game inspirée des mécaniques de jeux d'arène. Le code et les ressources visuelles doivent être originaux : ne pas extraire, copier ou intégrer les fichiers protégés, le code propriétaire, les logos ou les illustrations de Brawl Stars / Null's Brawl. Les personnages et éléments reconnaissables devront être redessinés en créations originales ou remplacés par des équivalents originaux.

## Règle de conservation du périmètre

Ce document regroupe toutes les fonctions du cahier des charges fourni par l'utilisateur et ses compléments. Aucune fonction ne peut être supprimée silencieusement. Une fonction non livrée doit rester marquée « à faire » ou « partielle » dans le suivi. Un écran sans logique fonctionnelle ne compte jamais comme une fonction terminée.

## 1. Matériel, SDK et architecture

- Cible : NumWorks N0120, 320×240, clavier physique, Epsilon 26.4.x.
- C++ natif ARM avec EADK, `arm-none-eabi-g++`, `nwlink`, Makefile et GitHub Actions.
- Boucle temps réel avec delta time, cadence visée 30–60 FPS selon les mesures réelles.
- Aucune allocation dynamique répétée dans la boucle de frame ; structures compactes, tableaux statiques à capacité bornée, limites vérifiées.
- Rendu uniquement des objets visibles ; pas de recalcul/dessin inutile.
- `Back` ouvre Pause ; Reprendre ou Quitter vers le lobby ; quitter demande confirmation Oui/Non.
- API EADK vérifiée dans les headers et exemples réellement disponibles ; aucune fonction inventée.
- Fallbacks sûrs quand un tableau d'objets est plein ; aucune écriture hors limites.

## 2. Catalogue des combattants

Le catalogue central extensible doit pouvoir contenir le roster demandé par le cahier des charges initial, de Shelly et Nita aux personnages les plus récents, avec :
- ID, nom, rareté (Starter, Rare, Super Rare, Épique, Mythique, Légendaire, Ultra), classe (Dégâts, Tank, Assassin, Soutien, Tireur, Contrôle, Lanceur).
- PV de base, vitesse, dégâts, portée, vitesse projectile, munitions max, recharge, nombre de projectiles, dispersion, tir par-dessus obstacles, rayon de zone.
- Attaque principale avec comportement dédié : trajectoire, portée, cadence, nombre de projectiles, dégâts, zone, rebonds/percement/corps-à-corps si applicable.
- Super : nom, charge requise, type, dégâts, portée, zone et effet.
- Gadget : nom, charges par partie, type et effet.
- Identité visuelle originale : silhouette, tête, arme, accessoires, palette, animations et détails propres.
- Animations minimales : repos, déplacement, attaque, dégâts, élimination, Super.
- Plusieurs skins/variantes réellement visibles, sélectionnables et déblocables.
- Personnages verrouillés consultables dans le catalogue.
- Statistiques calculées depuis la donnée centrale et le niveau ; ne pas dupliquer les valeurs dans plusieurs systèmes.
- Données officielles seulement si vérifiées et utilisables ; valeurs approximatives clairement documentées. Ne pas inventer une précision factice.

Progression : niveaux de puissance 1–11, rang, trophées par combattant et total ; tous les combattants accessibles/déblocables sans paywall dans le mode local ; monnaies Trophées, Pièces, Gemmes, Points de Pouvoir, Blings/Crédits et stock de Prix Starr.

## 3. Prix Starr

- Cinq raretés : Rare, Super Rare, Épique, Mythique, Légendaire.
- Ouverture interactive avec OK à chaque étape, progression/impact, secousse, flash et amélioration éventuelle de rareté.
- Révélation finale explicite de la rareté et du lot : combattant, skin, pièces, points de pouvoir, gemmes ou trophées bonus.
- Mode de tirage : probabilités réalistes, taux boostés, garantie Mythique/Légendaire pour tests locaux.
- Récompenses appliquées à la progression, sauvegardées et vérifiées ; aucune récompense fictive purement visuelle.

## 4. Lobby, menus et magasin

Lobby 320×240 :
- Bandeau : trophées totaux, pièces, gemmes, disponibilité Prix Starr/cadeau quotidien.
- Personnage sélectionné et skin, nom, rareté, niveau, trophées ; changement rapide.
- Navigation : JOUER, BRAWLERS, PRIX STARR, MAGASIN, ROUTE DES TROPHÉES, SAUVEGARDE/OPTIONS.
- Sélecteur de combattant et de skin.
- Magasin avec cadeaux quotidiens gratuits : cycle jour par jour, récompenses (pièces, Prix Starr, gemmes, points de pouvoir, skin/Prix Starr supérieur), état « Récupéré aujourd'hui » / « Gratuit ! », validation OK.
- Achats locaux de Prix Starr x1/x5/x10, packs de monnaies et skins ; aucune vraie transaction ni paiement.
- Horloge locale pour le cycle quotidien ; sans serveur, pas de synchronisation distante ni protection anti-triche.

## 5. Route des trophées et sauvegardes

- Paliers navigables : 0, 50, 100, 200, 350, 500, 750, 1000, 1500, 2000, 3000, 5000+ et récompenses associées.
- Récompenses réclamables quand le seuil est atteint ; état réclamé persistant.
- Gain/perte de trophées en fin de partie selon mode, résultat et classement.
- Code de sauvegarde alphanumérique compact : export/import de trophées, devises, combattant actif, niveaux, déblocages, skins, paramètres et états de récompenses.
- Sauvegarde locale persistante automatique après changements importants et fin de partie.
- Validation d'intégrité, version de format, gestion de code incomplet/incorrect, migration si possible, reset avec confirmation.
- Ne jamais prétendre à une persistance si l'API EADK utilisée ne permet pas de conserver les données après fermeture ; vérifier le mécanisme de stockage réellement disponible.

## 6. Arènes et caméra

- Monde plus grand que l'écran ; caméra centrée et fluide, bornes de carte.
- Tuiles : 0 sol, 1 mur indestructible, 2 mur/caisse destructible avec PV, 3 buisson furtif, 4 zone spéciale/boost.
- Collisions solides et cohérentes ; aucune apparition dans un mur ou zone inaccessible ; chemins praticables, couloirs et zones de combat.
- Caisses/murs réagissent visuellement aux dégâts et disparaissent à zéro PV.
- Buissons cachent réellement les combattants aux ennemis éloignés ; tir ou proximité révèle.
- Génération adaptée au mode, positions de spawn valides, pas de passages totalement bloqués.
- Objets hors écran non dessinés.

## 7. Quatre modes obligatoires

1. **Survivant solo** : 8–10 combattants (joueur + bots), caisses, cubes de pouvoir augmentant PV max/dégâts, gaz toxique en phases, dégâts croissants hors zone, classement jusqu'au 1er, trophées.
2. **Razzia de Gemmes** : 3v3 ou FFA/équipes, apparition périodique au centre, collecte, compte à rebours quand une équipe atteint au moins 10 gemmes, perte des gemmes à l'élimination.
3. **Brawl Ball** : deux cages, ballon avec vélocité/rebonds, ramassage au contact, tir/passe selon direction visée, buts et remise en jeu, victoire au score requis ou au chrono.
4. **Braquage** : coffre par camp avec PV, objectif de détruire le coffre adverse avant la fin ; sinon comparaison des dégâts en pourcentage.

## 8. Moteur de combat et capacités

- Déplacement directionnel, visée, collisions combattants/projectiles/murs/caisses/objets/limites.
- OK : attaque principale, munitions, recharge progressive ; tirs directs, éventail, corps-à-corps, zone, lanceur au-dessus des murs selon personnage.
- Touche dédiée Super (SHIFT/EXE ou mapping documenté) à 100 % ; charge par impacts et dégâts subis.
- Touche Gadget (ALPHA/ANS ou mapping documenté), charges limitées par partie.
- Jauges munitions/Super, PV, chiffres/flashs d'impact, particules, explosions.
- Dégâts directs, zone, continus, soins, boucliers ; effets temporaires ralentissement, accélération, poison, immobilisation, protection.
- Projectiles avec portée/durée de vie, suppression en sortie de zone ou collision.
- Attaques respectant les obstacles sauf exception explicite.
- Élimination uniquement à PV ≤ 0 ; soins plafonnés aux PV max ; invulnérabilité temporaire après réapparition lorsque le mode l'autorise.
- Statistiques et dégâts évoluent avec le niveau de puissance.

## 9. IA des bots

Profils réellement distincts :
- Débutant : réaction lente, visée imprécise, décisions simples.
- Normal : recherche de cibles, attaques raisonnables.
- Avancé : esquive, gestion des distances, Super.
- Expert : tactique, obstacles, objectifs.

Comportements :
- Navigation évitant murs et gaz ; anti-blocage.
- Ne pas tous converger sans raison ; ne pas tirer dans le vide en continu.
- Changer de cible selon situation ; distance adaptée à la portée.
- Buissons utilisés intelligemment ; pas de détection automatique des joueurs cachés.
- Ressources et objectifs contestés ; stratégie adaptée au mode.
- Munitions, recharge, Super et Gadget gérés.
- Nombre de bots choisi selon mesures mémoire/performance, sans bots statiques artificiels.

## 10. UI, navigation et pause

- Tous les écrans utilisables au clavier uniquement.
- Surbrillance/c curseur clair ; indications OK/Retour visibles.
- Confirmation des actions importantes, transitions courtes, feedback de récompense et erreurs compréhensibles.
- Aucun menu sans sortie ; aucun texte hors écran.
- Écrans de chargement uniquement si nécessaires.
- Back en combat : pause, reprise, quitter lobby avec confirmation Oui/Non.

## 11. Options et statistiques

- Réglages : noms, couleurs, affichage masse/indicateurs si pertinents, thème sombre, ignorer animations/statistiques, affichage skins.
- Mode de tirage des Prix Starr.
- Statistiques de partie et résultats ; replay/menu ; mise à jour progression.
- Paramètres sauvegardés durablement.

## 12. Tests, validation et livraison

- Compilation complète et vrai .nwa.
- Vérification erreurs/avertissements importants, mémoire, limites et stabilité.
- Tests unitaires/logiques des collisions, dégâts, munitions, Super/Gadget, bots, quatre modes, récompenses, cadeaux quotidiens, Route des trophées, codes de sauvegarde et commandes clavier.
- Test de parties longues ; validation sur simulateur puis sur N0120 physique.
- CI réussie ≠ preuve de FPS ou RAM sur calculatrice.
- Livrer sources, Makefile, configuration, README, .nwa, instructions, rapport des fonctions terminées/partielles/non terminées et limites.
- Conserver des commits et versions compilables.

## 13. Ordre de réalisation sans réduction du périmètre

1. Audit EADK, compilation, stockage et limites réelles ; squelette propre.
2. Types centraux, rendu, boucle, navigation, sauvegarde versionnée.
3. Premier combattant original, déplacement, visée, attaques, collisions, un bot actif ; boucle de match jouable.
4. Moteur générique de personnages, niveaux, Super, Gadget, skins.
5. Cartes, murs, caisses, buissons, caméra.
6. Quatre modes complets.
7. IA multi-profils et équilibrage.
8. Lobby, catalogue complet, boutique, Prix Starr, cadeaux, route des trophées.
9. Sauvegarde finale, tests, optimisation, NWA.
10. Extension du catalogue au roster complet, contenu additionnel et vérification des données.

Les étapes sont un ordre d'intégration, pas une autorisation à supprimer les éléments ultérieurs.
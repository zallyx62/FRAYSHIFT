# FRAYSHIFT

FPS d'arène par équipes, **gratuit**, en cours de construction sous **Unreal Engine 5.8** (projet Blueprint + petit module C++). Cible actuelle : PC Windows.

> **Nom :** FRAYSHIFT est le nom public du jeu. « RIXE » est l'ancien nom de code : il reste dans les dossiers `Content/Rixe`, les Blueprints, les scripts `Tools/rixe_*` et les documents `*_RIXE.md` jusqu'à leur renommage dans l'éditeur Unreal (le nom RIXE est déjà utilisé par un autre jeu sur Steam). La disponibilité de la marque FRAYSHIFT (EUIPO, INPI) reste à vérifier.

**Jeu entièrement gratuit :** aucun contenu payant, ni skin, ni DLC, ni pack, ni monnaie premium, ni avantage payant. Tout le contenu et toutes les mises à jour sont gratuits pour tous les joueurs (décision du propriétaire du 2 décembre 2026).

**Priorités plateformes :** PC Windows en priorité absolue jusqu'à l'achèvement et à la validation formelle de la version PC ; Steam Deck ensuite, comme objectif de compatibilité du même jeu via Proton (phase 8) ; PlayStation 5 et PlayStation 4 à long terme, après validation PC et Steam Deck (phase 9). Une première build Windows jouable ne déclenche pas à elle seule le travail Steam Deck. La compatibilité Steam Deck n'implique pas une publication sur la boutique Steam.

## État (mis à jour le 2 décembre 2026)

| Phase | Contenu | Statut |
| --- | --- | --- |
| 0 | Sécurisation et état des lieux | Validée |
| 1 | Première boucle FPS Windows jouable | Validée |
| 2 | Combat, autorité serveur, réseau, carte pilote | En cours, non validée (testée sur un seul PC, en boucle locale) |
| 3 | EOS et parties privées entre amis | En cours, non validée |
| 4 à 9 | Matchmaking public, données et progression, qualité/alpha, version PC complète, Steam Deck, consoles | Pas commencées |

Lecture rapide : [ROADMAP.md](ROADMAP.md). Seule référence des preuves : [SUIVI_PHASES_RIXE.md](SUIVI_PHASES_RIXE.md). Aucune phase au-delà de la 1 n'est déclarée validée. Le détail des modifications faites dans Unreal est dans [UNREAL.md](UNREAL.md).

Une **build de test gratuite et non commerciale** (`v0.1.0-test.1`) est publiée dans les [Releases](https://github.com/zallyx62/FRAYSHIFT/releases). C'est une version de test, pas une sortie officielle.

La protection des branches `main` et `jeu-unreal` est active depuis le 29 novembre 2026 (rulesets importés depuis [`.github/rulesets/`](.github/rulesets/README.md)) ; le détail et les contrôles à refaire après tout changement sont dans [GITHUB_BRANCH_PROTECTION.md](GITHUB_BRANCH_PROTECTION.md).

## Reprendre le projet avec Claude

À chaque nouvelle session, Claude doit commencer par lire [CLAUDE.md](CLAUDE.md), puis suivre sa procédure obligatoire de reprise. La référence fonctionnelle est découpée dans [spec/INDEX.md](spec/INDEX.md) et les fichiers de section `spec/*.md` ; [CAHIER_DES_CHARGES_RIXE.md](CAHIER_DES_CHARGES_RIXE.md) est le miroir agrégé généré. [DECISIONS_GAMEPLAY_2026-11-25.md](DECISIONS_GAMEPLAY_2026-11-25.md) consigne les règles de gameplay approuvées et leurs valeurs de réglage provisoires ; [SUIVI_PHASES_RIXE.md](SUIVI_PHASES_RIXE.md) indique uniquement les phases et preuves réellement vérifiées. Ne pas reprendre une ancienne branche documentaire ni se fier à un ancien résumé de conversation.

Le dépôt accueille le projet Unreal du jeu. Le projet part du modèle « First Person / Arena Shooter » fourni avec le moteur, puis est adapté : arène, règles de match par équipes, bots, interface, réglages.

## Validation automatique du dépôt

Le workflow GitHub Actions vérifie la cohérence du cahier agrégé avec les fichiers `spec/`, la configuration JSON du projet, les références des assets de démarrage, la syntaxe Python, les métadonnées des armes et l'existence de leurs Blueprints, la désactivation du ray tracing matériel, la structure des scripts `Tools/dsl/` et la règle de visibilité des armes de la lunette, ainsi que les sorties des générateurs OBJ et PNG. La liste de référence est `Tools/validate_project.py`. **Ces contrôles statiques ne lancent pas Unreal Engine, ne compilent pas les Blueprints ou les shaders, ne testent pas le réseau et ne remplacent pas une build Windows.**

## Ouvrir le projet

1. Installer Unreal Engine 5.8 (Epic Games Launcher).
2. Cloner ce dépôt.
3. Ouvrir `fps.uproject` à la racine du dépôt. Le jeu démarre sur l'arène `Variant_Shooter/Lvl_ArenaShooter`.

Le projet contient un petit module C++ (`Source/fps`) : l'ouverture ou la compilation demande un environnement de build C++ pour Unreal (Visual Studio avec les composants Unreal). Il n'existe pas encore de cible serveur dédié (`Server.Target.cs`) : le modèle réseau actuel est le serveur d'écoute (un joueur héberge).

## Jouer à plusieurs : état actuel

- **Connexion directe par IP** (port UDP 7777) : un joueur héberge, les autres le rejoignent. Hors réseau local, cela peut nécessiter une configuration du routeur ou un réseau virtuel.
- **Connexion EOS anonyme** : fonctionne en éditeur et en build locale (identifiants EOS tenus hors du dépôt).
- **Code de partie privée partageable**, appuyé sur un salon EOS non listé. Le passage par relais/P2P EOS existe en prototype, **désactivé par défaut**.
- **Sécurité minimale de la communauté :** anti-spam du chat, sourdine locale, blocage et signalement (voir les commandes ci-dessous). Aucune sanction automatique. Règles de confidentialité en brouillon dans [PRIVACY_RULES.md](PRIVACY_RULES.md).

**Important : tout cela n'a été testé que sur un seul PC (boucle locale). Aucun test sur machines séparées ni sur Internet n'est enregistré.** Pas encore disponibles : matchmaking public, invitations d'amis, voix via EOS. Leur réalisation suit les phases 3 et 4 de la section 12 du cahier des charges. Ne pas les présenter comme disponibles.

## Touches

| Action | Touche |
| --- | --- |
| Se déplacer | ZQSD ou WASD, ou flèches |
| Regarder / viser (zoom) | souris / maintenir clic droit |
| Sauter | Espace |
| Sprinter | maintenir Maj gauche |
| S'accroupir | C (appui) ou maintenir Ctrl gauche |
| Tirer / recharger | clic gauche / R |
| Arme principale / secondaire | 1 / 2 (touches & / é en AZERTY), molette pour alterner |
| Chat écrit | Entrée (Entrée pour envoyer, Échap pour annuler) |
| Chat vocal | maintenir V |
| Menu et réglages | M (ou Échap en jeu compilé) |

Toutes les touches se changent dans **Menu > Touches** (clic sur la case, puis appui sur la nouvelle touche) ; elles sont enregistrées et rechargées au prochain lancement. La visée peut se faire en maintenant ou en basculant (Menu > Commandes).

**Commandes du chat :** `/block nom`, `/unblock nom`, `/blocks` (blocage local) ; `/report nom catégorie [contexte]` (signalement, envoyé seulement si les deux joueurs ont une identité EOS) ; `/mute` (sourdine du chat) ; `/xhair` (réticule personnalisable : forme, couleur, presets, profils ; l'onglet de réglages avec aperçu reste à faire et ce réticule n'a pas encore été vérifié à l'écran).

## Licence

Le code source et les outils logiciels originaux de RIXE sont mis à disposition en **source disponible** sous [PolyForm Noncommercial 1.0.0](LICENSE). Les créations artistiques et la documentation originales (modèles 3D, textures, skins, sons, musiques, animations, illustrations, documents) relèvent de [CC BY-NC 4.0](LICENSE-ARTWORK.md). Chaque licence ne couvre que les éléments originaux et vérifiés listés dans [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Les usages, modifications et redistributions non commerciaux sont autorisés sous leurs conditions ; **aucun droit commercial n'est accordé aux utilisateurs**. Ces licences ne sont pas de l'open source au sens de l'OSI.

Les licences RIXE ne couvrent jamais Unreal Engine, les éléments Epic, les plugins ou les autres contenus tiers : ceux-ci restent sous leurs licences propres. Voir l'[inventaire détaillé des 539 paquets](ASSET_PROVENANCE_AUDIT.md) et le [manifeste fichier par fichier](ASSET_PROVENANCE_MANIFEST.json). Pour comparer les binaires avec un projet de référence vierge Unreal 5.8, utiliser `Tools/audit_template_provenance.py` selon la procédure de l'inventaire ; aucun fichier ne passe automatiquement en état autorisé. Pour Fab, le périmètre est limité aux ressources gratuites : choisir uniquement les fiches qui affichent Fab Standard ou CC BY. Les sources Fab Standard restent dans les dossiers locaux ignorés par Git ; les assets CC BY peuvent être versionnés avec leur attribution si la fiche l'autorise. Voir [la décision Fab/Unreal](FAB_UNREAL_LICENSE_DECISION_2026-11-28.md), [la décision de licence du 1er décembre](PRIORITY_LICENCE_RESOLUTION_2026-11-29.md) et [LICENCE_DISTRIBUTION.md](LICENCE_DISTRIBUTION.md). Ce n'est pas un avis juridique : aucune revue juridique qualifiée n'a été faite.

**Parité du contenu :** tous les joueurs ont le même contenu et le même catalogue, sans différence selon la plateforme ou la région. Les réglages graphiques locaux peuvent adapter le rendu aux performances de chaque machine ; ils ne doivent pas retirer de contenu, modifier le gameplay ou procurer un avantage compétitif. Cela ne promet pas un rendu pixel pour pixel identique sur des matériels différents.

Les contributions externes ne seront intégrées à une version officielle qu'après accord écrit distinct, vérifié juridiquement. Voir [CONTRIBUTING.md](CONTRIBUTING.md). Les apports déjà présents doivent être audités individuellement.

## Dossier `prototype-web`

Première piste, mise de côté : un moteur 3D pour navigateur (WebGL2) et une couche réseau, écrits avant le passage sous Unreal. Ce n'est pas un jeu jouable ; `demo.html` affiche seulement une scène de test du moteur.

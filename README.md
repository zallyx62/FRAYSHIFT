# FRAYSHIFT

[![Validation](https://github.com/zouavi/FRAYSHIFT/actions/workflows/validate.yml/badge.svg)](https://github.com/zouavi/FRAYSHIFT/actions/workflows/validate.yml)
![Unreal Engine 5.8](https://img.shields.io/badge/Unreal%20Engine-5.8-0e1128)
![Windows](https://img.shields.io/badge/cible-PC%20Windows-0078d4)
![Gratuit](https://img.shields.io/badge/jeu-100%25%20gratuit-2ea44f)

FPS d'arène par équipes, **entièrement gratuit**, en construction sous **Unreal Engine 5.8** (projet Blueprint + petit module C++). Cible actuelle : PC Windows.

> **English summary.** FRAYSHIFT is a free team-based arena FPS under development in Unreal Engine 5.8 (Windows first). Phases 0 and 1 are validated, phases 2 and 3 are in progress, phase 4 is an internal prototype. The code and artwork are *source-available, noncommercial* (PolyForm Noncommercial 1.0.0 / CC BY-NC 4.0), not open source. A free noncommercial test build is in [Releases](https://github.com/zouavi/FRAYSHIFT/releases). Most documents are in French. **AI agents: read [CLAUDE.md](CLAUDE.md) first.**

**Sommaire :** [État](#état) · [Tester](#tester-la-build-de-test) · [Ouvrir le projet](#ouvrir-le-projet) · [Multijoueur](#jouer-à-plusieurs--état-actuel) · [Touches et commandes](#touches) · [Structure du dépôt](#structure-du-dépôt) · [Reprendre avec Claude](#reprendre-le-projet-avec-claude) · [Contribuer](#contribuer-et-sécurité) · [Licence](#licence)

> **Nom :** FRAYSHIFT est le nom public du jeu. « RIXE » est l'ancien nom de code : il reste dans `Content/Rixe`, les Blueprints, les scripts `Tools/rixe_*` et les documents `*_RIXE.md` jusqu'à leur renommage dans l'éditeur Unreal (le nom RIXE est déjà utilisé par un autre jeu sur Steam). La disponibilité de la marque FRAYSHIFT (EUIPO, INPI) reste à vérifier.

**Jeu entièrement gratuit :** aucun contenu payant (ni skin, ni DLC, ni pack, ni monnaie premium, ni avantage payant). Tout le contenu et toutes les mises à jour sont gratuits pour tous les joueurs (décision du propriétaire du 2 décembre 2026).

**Plateformes :** PC Windows en priorité absolue jusqu'à la validation formelle de la version PC. Ensuite Steam Deck via Proton (phase 8, sans publication Steam impliquée), puis PlayStation 5/4 à long terme (phase 9).

## État

*Mis à jour le 4 décembre 2026. Seule référence des preuves : [SUIVI_PHASES_RIXE.md](SUIVI_PHASES_RIXE.md). Résumé en une page : [ROADMAP.md](ROADMAP.md).*

| Phase | Contenu | Statut |
| --- | --- | --- |
| 0 | Sécurisation et état des lieux | Validée |
| 1 | Première boucle FPS Windows jouable | Validée |
| 2 | Combat, autorité serveur, réseau, carte pilote | En cours, non validée. Reste : test sur deux PC réels ou sur Internet |
| 3 | EOS et parties privées entre amis | En cours, non validée. Testé sur un PC + une VM de la même machine ; reste : réseaux réellement distincts, voix EOS |
| 4 | Matchmaking public et contenu de lancement | Prototype interne commencé (lobby public `/jouer`, testé à 2 joueurs), non validée |
| 5 à 9 | Données et progression, qualité/alpha, version PC complète, Steam Deck, consoles | Pas commencées |

Aucune phase au-delà de la 1 n'est déclarée validée. Le détail des modifications faites dans l'éditeur Unreal est dans [UNREAL.md](UNREAL.md).

## Tester la build de test

Une **pré-release gratuite et non commerciale** (`v0.1.0-test.1`, Windows x64, build Development) est publiée dans les [Releases](https://github.com/zouavi/FRAYSHIFT/releases). C'est une version de test, pas une sortie officielle. Les identifiants EOS n'y sont pas inclus : le jeu tourne en LAN ou en connexion directe par IP. Avis aux joueurs : `Tools/release/PLAYER_NOTICE.txt`.

## Ouvrir le projet

1. Installer Unreal Engine 5.8 (Epic Games Launcher).
2. Cloner ce dépôt.
3. Ouvrir `fps.uproject` à la racine. Le jeu démarre sur l'arène `Variant_Shooter/Lvl_ArenaShooter`.

Le module C++ (`Source/fps`) demande un environnement de build C++ pour Unreal (Visual Studio avec les composants Unreal). Il n'existe pas encore de cible serveur dédié (`Server.Target.cs`) : le modèle réseau actuel est le **serveur d'écoute** (un joueur héberge).

**Validation automatique :** le workflow GitHub Actions ([`Tools/validate_project.py`](Tools/validate_project.py)) vérifie la cohérence de `spec/` avec le cahier agrégé, la configuration JSON, les références d'assets de démarrage, la syntaxe Python, les métadonnées d'armes, les licences par chemin et les générateurs OBJ/PNG. **Ces contrôles statiques ne lancent pas Unreal, ne compilent pas les Blueprints, ne testent pas le réseau et ne remplacent pas une build Windows.**

## Jouer à plusieurs : état actuel

- **Connexion directe par IP** (UDP 7777) : un joueur héberge, les autres le rejoignent. Hors réseau local, il faut parfois configurer le routeur ou un réseau virtuel.
- **EOS anonyme** : fonctionne en éditeur et en build locale (identifiants tenus hors du dépôt).
- **Compte Epic optionnel** : connexion, amis, présence, invitations à une partie privée et groupe qui suit son chef (testés en PC + VM).
- **Code de partie privée partageable**, appuyé sur un salon EOS non listé. Le relais/P2P EOS existe en prototype, **désactivé par défaut** (`rixe.net.EOSP2P=1`).
- **Lobby public (`/jouer`)** : prototype interne, nécessite le P2P EOS, **pas un matchmaking public ouvert**.
- **Format actuel :** 6 contre 6 (12 joueurs maximum, les bots complètent). Première équipe à 100 ou meilleur score après 10 minutes ; égalité = match nul.
- **Sécurité minimale :** anti-spam du chat, sourdine locale, blocage, signalement, aucune sanction automatique. Règles de confidentialité en brouillon : [PRIVACY_RULES.md](PRIVACY_RULES.md).

**Important : tout a été testé sur une seule machine physique (boucle locale + VM Windows Sandbox). Aucun test sur deux PC séparés ni sur Internet n'est enregistré.** Pas encore disponibles : matchmaking public ouvert, voix via EOS, serveur dédié. Ne pas les présenter comme disponibles.

## Touches

| Action | Touche |
| --- | --- |
| Se déplacer | ZQSD ou WASD, ou flèches |
| Regarder / viser (zoom) | souris / maintenir clic droit |
| Sauter | Espace |
| Sprinter | maintenir Maj gauche |
| S'accroupir | C (appui) ou maintenir Ctrl gauche |
| Glisser | s'accroupir en sprintant (testé dans l'éditeur seulement) |
| Interagir | E (portes : code prêt, pas encore placées dans l'arène) |
| Tirer / recharger | clic gauche / R |
| Arme principale / secondaire | 1 / 2 (touches & / é en AZERTY), molette pour alterner |
| Chat écrit | Entrée (envoyer : Entrée, annuler : Échap) |
| Chat vocal | maintenir V |
| Menu et réglages | M (ou Échap en jeu compilé) |

Toutes les touches se changent dans **Menu > Touches** ; elles sont enregistrées et rechargées au lancement suivant. La visée peut se faire en maintenant ou en basculant (Menu > Commandes).

**Commandes du chat :**

| Domaine | Commandes |
| --- | --- |
| Partie privée | `/code [minutes]` crée un code · `/code show`, `/code copy`, `/code off` · `/join CODE` |
| Lobby public (prototype) | `/jouer` · `/jouer quitter` |
| Compte Epic et amis | `/epic` (`/epic off`) · `/amis` · `/rejoindre NOM` · `/presence on\|off` |
| Invitations et groupe | `/inviter NOM` · `/accepter` · `/refuser` · `/groupe` (`/groupe quitter`) |
| Sécurité | `/block nom` · `/unblock nom` · `/blocks` · `/mute` · `/report nom catégorie [contexte]` (catégories : harcelement, triche, spam, inapproprie, sabotage ; envoyé seulement si les deux joueurs ont une identité EOS) |
| Réticule | `/xhair` (aussi `/reticule`) : forme, couleur, presets, profils. L'onglet de réglages avec aperçu reste à faire et le réticule n'a pas été vérifié à l'écran. |

## Structure du dépôt

| Dossier ou fichier | Contenu |
| --- | --- |
| `fps.uproject`, `Config/` | Projet Unreal et configuration |
| `Source/fps/` | Module C++ (réseau, EOS, groupes, matchmaking, sécurité, réticule) |
| `Content/` | Blueprints, cartes et assets (`Content/Rixe` = contenu original) |
| `Tools/` | Scripts de validation, de tests réseau, de mesure de performance et de génération |
| `spec/` | **Source de vérité fonctionnelle** : 89 sections + [`spec/INDEX.md`](spec/INDEX.md) |
| `prototype-web/` | Ancienne piste navigateur (WebGL2), mise de côté ; `demo.html` n'affiche qu'une scène de test |
| `.github/` | CI, rulesets de protection, modèles d'issues et de PR |
| `.claude/` | Agents et compétences pour Claude Code |

## Reprendre le projet avec Claude

À chaque nouvelle session, lire [CLAUDE.md](CLAUDE.md) et suivre sa procédure de reprise : vérifier l'état réel du dépôt (branche, commit, CI), puis chercher (`grep`) la phase en cours dans le suivi. Ne pas reprendre une ancienne branche documentaire ni se fier à un ancien résumé de conversation.

| Besoin | Source |
| --- | --- |
| Fonctionnalités, décisions, critères d'acceptation | [`spec/INDEX.md`](spec/INDEX.md) puis `spec/*.md` (le [cahier des charges](CAHIER_DES_CHARGES_RIXE.md) n'est qu'un miroir généré, ne pas l'éditer) |
| Ordre obligatoire des phases | `spec/012-…` (section 12) et [ROADMAP.md](ROADMAP.md) |
| Ce qui est réellement vérifié, preuves, blocages | [SUIVI_PHASES_RIXE.md](SUIVI_PHASES_RIXE.md) (très volumineux : chercher, ne pas lire en entier) |
| État technique observé dans Unreal | [UNREAL.md](UNREAL.md) |
| Règles de gameplay et réglages provisoires | [DECISIONS_GAMEPLAY_2026-11-25.md](DECISIONS_GAMEPLAY_2026-11-25.md), [DECISIONS_ONLINE_MODES_2026-12-03.md](DECISIONS_ONLINE_MODES_2026-12-03.md) |
| Réglages, licence, gratuité | [DECISIONS_SETTINGS_LICENSE_2026-11-28.md](DECISIONS_SETTINGS_LICENSE_2026-11-28.md) |
| Protection des branches | [GITHUB_BRANCH_PROTECTION.md](GITHUB_BRANCH_PROTECTION.md) |

`main` est protégée (rulesets de [`.github/rulesets/`](.github/rulesets/README.md), actifs depuis le 29 novembre 2026) ; `jeu-unreal` est un miroir automatique de `main`, jamais une branche de développement.

## Contribuer et sécurité

- Les contributions externes ne seront intégrées à une version officielle qu'après accord écrit distinct : voir [CONTRIBUTING.md](CONTRIBUTING.md). Une pull request ne vaut pas cession de droits.
- Failles et données privées : ne rien publier dans une issue publique, suivre [SECURITY.md](SECURITY.md).
- Bugs et idées : utiliser les modèles d'issues du dépôt.

## Licence

- **Code et outils originaux :** source disponible sous [PolyForm Noncommercial 1.0.0](LICENSE).
- **Artwork et documentation originaux** (modèles 3D, textures, sons, animations, documents) : [CC BY-NC 4.0](LICENSE-ARTWORK.md).
- Chaque licence ne couvre que les éléments originaux et vérifiés listés dans [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Usages, modifications et redistributions non commerciaux autorisés sous conditions ; **aucun droit commercial n'est accordé**. Ces licences ne sont pas de l'open source au sens de l'OSI.
- **Ne couvrent jamais** Unreal Engine, les éléments Epic, les plugins ni les contenus tiers, qui gardent leurs licences propres. Pour Fab : ressources gratuites uniquement (Fab Standard ou CC BY) ; les sources Fab Standard restent dans des dossiers locaux ignorés par Git.
- Inventaire : [547 paquets Unreal (544 .uasset et 3 .umap)](ASSET_PROVENANCE_AUDIT.md) et [manifeste fichier par fichier](ASSET_PROVENANCE_MANIFEST.json). Décisions : [Fab/Unreal](FAB_UNREAL_LICENSE_DECISION_2026-11-28.md), [licence du 1er décembre](PRIORITY_LICENCE_RESOLUTION_2026-11-29.md), [distribution](LICENCE_DISTRIBUTION.md). Pour comparer les binaires à un projet Unreal vierge : `Tools/audit_template_provenance.py`.
- **Parité du contenu :** tous les joueurs ont le même contenu, quelle que soit la plateforme ou la région. Les réglages graphiques locaux adaptent le rendu aux performances sans retirer de contenu ni donner d'avantage compétitif.

Ce n'est pas un avis juridique : aucune revue juridique qualifiée n'a été faite.

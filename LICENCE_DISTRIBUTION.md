# RIXE — registre de compatibilité des licences et de distribution

**Statut : BLOQUANT POUR LA DISTRIBUTION D'UNE BUILD PUBLIQUE OU COMMERCIALE.**  
Le dépôt source est actuellement public. Le présent registre ne constitue ni une validation juridique ni une autorisation d'Epic.

**Limite importante :** le statut `BLOCKED_PENDING_VERIFICATION` des 539 assets Unreal est une règle de suivi, pas un contrôle d'accès. Tant que ces fichiers restent versionnés dans ce dépôt public, ils sont accessibles au clonage et au téléchargement ; la CI ne bloque pas cette exposition. Leur présence publique n'établit pas à elle seule une violation, mais elle ne doit pas être confondue avec une interdiction technique de redistribution. Aucun asset ni historique Git n'est supprimé ou réécrit dans le cadre de cet audit.

## Architecture de licences retenue

- **Logiciel et code source RIXE originaux : PolyForm Noncommercial 1.0.0**, dans le périmètre strict de `THIRD_PARTY_NOTICES.md` et du fichier `LICENSE`.
- **Œuvres artistiques et documentation RIXE originales : CC BY-NC 4.0**, dans le périmètre strict de `THIRD_PARTY_NOTICES.md` et du fichier `LICENSE-ARTWORK.md`.
- Les deux régimes sont « source available » / non commerciaux, pas des licences open source OSI. Ils permettent la consultation, l'étude, la modification et le partage non commercial dans leurs périmètres respectifs, mais aucun droit commercial n'est accordé aux utilisateurs.
- Le titulaire conserve la possibilité d'exploiter commercialement les seuls droits qu'il possède ou contrôle et peut accorder une autorisation commerciale distincte par écrit. Aucune licence n'attribue au titulaire les droits d'un contributeur tiers sans cession ou autorisation valable.
- Cette séparation est plus adaptée que l'usage de PolyForm seul pour tous les fichiers : le texte officiel PolyForm accorde des droits sur le « software », tandis que Creative Commons indique que ses licences conviennent aux éléments artistiques séparés d'un jeu (art et musique) et à la documentation, mais recommande des licences spécialisées pour les logiciels.
- Aucun droit d'Epic, d'un contributeur externe ou d'un tiers n'est transféré par ces décisions.

## Compatibilité Unreal / Epic

L'EULA Unreal actuelle (consultée le 28 novembre 2026) :

- Définit les « Examples » comme le code, les illustrations et les autres contenus situés dans les dossiers Samples et Templates de l'installation (§1).
- Autorise la distribution des Examples, y compris modifiés, en code source ou objet à tout tiers (§5(b)).
- Interdit de combiner, distribuer ou utiliser la technologie sous licence avec du code/contenu sous une licence qui imposerait directement ou indirectement d'autres termes à tout ou partie de cette technologie (§6(c)).
- Cite GPL, LGPL (sauf simple liaison dynamique de bibliothèque partagée) et CC BY-SA comme exemples de licences non compatibles. Elle ne nomme ni PolyForm Noncommercial ni CC BY-NC 4.0 ; cette absence n'est pas une approbation expresse.
- Pour un produit distribué incorporant la Licensed Technology, impose que celle-ci soit en code objet et fasse partie intégrante/inséparable du produit (§4). Les conditions de l'EULA imposent également certaines clauses à l'accord utilisateur final et aux crédits.

Le README indique que le projet provient du modèle « First Person / Arena Shooter ». Il faut encore prouver, pour les fichiers réellement présents, qu'ils proviennent bien de la distribution Samples/Templates d'Unreal 5.8 et sont des « Examples » au sens de l'EULA. Ne pas étendre automatiquement cette autorisation aux assets Starter Content, Fab, Learn, Quixel, plugins ou packs externes.

### Frais Unreal Engine — indépendants de Fab

- Les développeurs qui utilisent Unreal uniquement pour créer des jeux proposés au grand public n'ont pas besoin de sièges pour cet usage (§6(a)). Pour les autres usages, l'exception personnelle/indie dispense de sièges tant que l'individu et son groupe de sociétés ont généré moins de 1 000 000 USD de chiffre d'affaires brut au cours des 12 derniers mois (§6(b)).
- Les royalties d'un Royalty Product ne sont dues qu'au-delà de 1 000 000 USD de revenus bruts cumulés sur la durée de vie du produit ; un trimestre civil sous 10 000 USD de revenus du produit est également exclu. Taux standard : 5 % des Royalty Revenue applicables ; 3,5 % si les conditions « Launch Everywhere with Epic Release » sont remplies.
- Les ventes du produit sur Fab Marketplace ou Epic Games Store sont exclues du calcul des Royalty Revenue selon l'addendum. Les seuils de Fab à 100 000 USD et d'Unreal à 1 000 000 USD sont des mécanismes distincts.

## Fab / Marketplace — décision opérationnelle

Il faut distinguer trois textes :

1. Le **Fab EULA** encadre les droits du client sur l'asset acquis. Le résumé officiel de la licence Standard indique qu'un asset peut être utilisé commercialement, modifié et intégré à un projet distribué commercialement ; l'asset ne peut pas être revendu ou redistribué seul. Epic précise que ce résumé n'est pas juridiquement contraignant : le texte complet du Fab EULA prévaut.
2. Le **Fab Distribution Agreement** encadre les droits et obligations de l'éditeur envers Epic. Le portail juridique Fab le liste séparément et l'onboarding éditeur demande de l'accepter. Son texte complet n'était pas accessible dans la page publique consultée pour cet audit.
3. L'ancien **Marketplace Distribution Agreement** reste accessible publiquement à l'URL Unreal Engine. Il comporte une définition de « Prohibited License » qui inclut certaines conditions de redistribution uniquement non commerciale ou de divulgation source et interdit certains contenus sous ces licences ou leurs dérivés (§2(c), §11). Ne pas supposer que ce contrat ancien est identique au contrat Fab actuel ; ne pas prétendre que le contrat actuel approuve PolyForm ou CC BY-NC.

**Règle RIXE appliquée :**
- Exclure de Fab les fichiers RIXE actuels sous PolyForm Noncommercial ou CC BY-NC 4.0 et leurs dérivés. Ne pas tenter de résoudre une éventuelle clause de licence prohibée par une simple double licence du même asset.
- Exclure les 539 paquets Unreal non vérifiés, les ressources Epic/Starter Content, les actifs Fab/Learn/Quixel, plugins et autres éléments tiers sans preuve et autorisation couvrant expressément la soumission.
- Réserver les futures publications Fab à une filière privée distincte : ressources nouvelles et indépendamment créées, non dérivées des contenus RIXE sous licences non commerciales ni d'assets Epic/tiers ; droits commerciaux entièrement détenus/contrôlés ; contributions couvertes par des accords écrits ; dépendances et marques vérifiées ; aucun PolyForm ni CC BY-NC appliqué au pack. Lire et conserver la version du Fab Distribution Agreement effectivement acceptée avant toute publication.
- À l'inverse, les assets acquis sur Fab sous licence Standard peuvent être intégrés commercialement à RIXE dans les limites de la licence affichée ; ne pas redistribuer l'asset seul et garder les sources dans le workflow privé autorisé aux collaborateurs. Les assets migrés de l'ancien UE Marketplace peuvent garder leur licence historique si la fiche produit l'indique.
- Les niveaux Personal/Professional concernent le chiffre d'affaires brut de l'acheteur sur les 12 derniers mois, pas les royalties Unreal ni les sièges développeur. Consulter le Fab EULA complet pour le cas exact à la frontière du seuil publié.

La procédure complète et les sources sont documentées dans [FAB_UNREAL_LICENSE_DECISION_2026-11-28.md](FAB_UNREAL_LICENSE_DECISION_2026-11-28.md).

## Périmètres des licences

| Catégorie | Licence | Périmètre provisoire | Exclusions / contrôle |
|---|---|---|---|
| Code/outils RIXE | PolyForm Noncommercial 1.0.0 | Outils Python/DSL, code web original, Blueprints de gameplay, Blueprints d'armes, mappings d'entrée, logique des widgets UI | Exclure les dépendances tierces, les fichiers de provenance incertaine et les ressources Epic |
| Art RIXE | CC BY-NC 4.0 | Modèles, meshes, textures, matériaux visuels, skins, UI textures, sons, musiques, animations, autres œuvres graphiques originales | Auteur, source, droits et attribution vérifiés asset par asset |
| Documentation RIXE | CC BY-NC 4.0 | Markdown racine, cahier des charges, sections `spec/**` | Vérifier les contributions rédactionnelles et conserver les attributions |
| Assets mixtes / non classés | Aucune licence RIXE déclarée | Maps `Content/Rixe/Maps/**`, external actors/objects, contenus mêlant Blueprints et données artistiques | Auditer les dépendances avant toute classification |
| Epic / tiers | Licence d'origine | Engine, Examples, Starter Content, Fab/Learn/Quixel, plugins, assets téléchargés | Respecter strictement les conditions propres à chaque fournisseur |

Les chemins proposés dans `THIRD_PARTY_NOTICES.md` sont des périmètres candidats, pas une preuve que chaque fichier est détenu ou librement redistribuable.

## Inventaire fichier par fichier — état au 28 novembre 2026

Le dépôt contient 539 fichiers `.uasset` / `.umap` dans l'arbre Git audité : 251 candidats au template Epic, 75 candidats RIXE et 213 données de maps externalisées. Ces catégories sont fondées sur les chemins, pas sur l'inspection interne des paquets. Le manifeste `ASSET_PROVENANCE_MANIFEST.json` conserve le chemin, la taille et l'empreinte Git de chaque fichier ; `ASSET_PROVENANCE_AUDIT.md` décrit la méthode et les preuves requises. À ce jour, les 539 entrées restent sans licence RIXE attribuée et bloquées pour redistribution tant que leur provenance, leurs titulaires et leurs conditions ne sont pas prouvés. La CI vérifie que le manifeste couvre tous les paquets binaires et qu'aucun contenu n'a changé sans réexamen.

## Project configuration and repository automation — scope pending classification

The current explicit RIXE licence path lists do not separately classify `fps.uproject`, `Config/**`, `.github/**`, `.gitattributes`, `.gitignore` or `ASSET_PROVENANCE_MANIFEST.json`. These files may mix owner-authored project changes with Unreal/template defaults, generated metadata or third-party material. Do not assume the PolyForm or CC BY-NC grant covers them solely because they are committed in this repository. Their provenance and rights must be classified before a downstream redistribution or a broader licence claim. See `THIRD_PARTY_NOTICES.md`.

## Règles de distribution à appliquer

1. **Dépôt source :** PolyForm pour le code RIXE d'origine, CC BY-NC pour l'art et la documentation RIXE d'origine ; chaque fichier doit être classé et droits vérifiés. Les contenus Epic/tiers restent sous leurs licences propres.
2. **Examples Unreal :** leur redistribution source est possible uniquement si la source depuis Samples/Templates et leur statut d'Example sont établis pour la version utilisée (§5(b)).
3. **Starter Content et contenus provenant d'autres canaux :** appliquer leur licence propre. Ne pas assimiler ces contenus aux Examples.
4. **Build du jeu :** les éléments Epic intégrés doivent être distribués dans les formats et conditions autorisés, notamment en code objet comme partie inséparable du produit. Prévoir un EULA utilisateur final approprié et les crédits/avis requis.
5. **Fab :** exclure les œuvres RIXE déjà sous PolyForm/CC BY-NC et leurs dérivés ; réserver toute future soumission à la filière Fab distincte et privée, indépendante et entièrement rights-cleared décrite dans `FAB_UNREAL_LICENSE_DECISION_2026-11-28.md`.
6. **Contributions :** ne pas considérer l'ouverture d'une PR comme une cession de droits. Aucune contribution externe ne doit entrer dans une release commerciale sans accord écrit distinct et examiné juridiquement, définissant les droits commerciaux nécessaires au propriétaire.
7. **Parité :** le contenu officiel et le catalogue cosmétique doivent être identiques et accessibles selon les mêmes règles à tous les joueurs ; aucune vente de skins exclusifs par des tiers ou avantage payant.
8. **Contrôle final :** refaire l'inventaire et le contrôle de licence sur l'artefact exact à publier, pas uniquement sur le dépôt de développement.

## Conclusion et portée de la décision

La question pratique Fab est tranchée : les assets Fab acquis peuvent être intégrés à RIXE selon leur licence ; les œuvres RIXE déjà sous licences non commerciales restent hors de Fab ; les futurs produits Fab seront créés dans une filière indépendante, privée et sans licence non commerciale appliquée. Cette séparation évite de changer les licences déjà approuvées pour le dépôt.

Cela ne vaut ni approbation d'Epic des licences RIXE ni clearance juridique de la build complète. La provenance des 539 paquets, les plugins, le package, le contrat vendeur Fab effectivement accepté et l'interaction réelle avec l'EULA Unreal §6(c) doivent encore être vérifiés avant distribution publique ou commerciale.

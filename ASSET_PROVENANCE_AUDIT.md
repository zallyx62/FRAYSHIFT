# RIXE — audit de provenance des assets Unreal

**Date de l'inventaire : 28 novembre 2026**  
**Branche source observée :** `main` (arbre Git utilisé pour construire `ASSET_PROVENANCE_MANIFEST.json`)  
**Statut juridique : BLOQUANT — aucune clearance globale des assets n'est établie par cet inventaire.**

## Résultat quantifié

Le dépôt contient **539 fichiers Unreal binaires** (`.uasset` / `.umap`) dans `Content/`. Le manifeste `ASSET_PROVENANCE_MANIFEST.json` recense chacun d'eux par chemin, taille et empreinte Git blob SHA-1.

| Classement provisoire par chemin | Fichiers | Signification |
|---|---:|---|
| Candidats au contenu du template Epic | 251 | Dossiers ressemblant au template ; l'origine Samples/Templates et le statut « Example » au sens de l'EULA restent à prouver |
| Candidats RIXE | 75 | Chemins sous `Content/Rixe/` ; cela ne prouve ni l'auteur, ni la propriété, ni l'absence de dépendances tierces |
| Données de maps mixtes | 213 | External Actors/Objects ; retrouver la map propriétaire, les références et la source |
| Origine indéterminée | 0 | Aucun classement fiable à partir du chemin |
| **Total** | **539** | Tous les fichiers restent non vérifiés |

## Ce qui a été vérifié

- Les chemins, tailles et empreintes des fichiers binaires sont issus de l'arbre Git de `main`.
- Aucun fichier Unreal n'a été supprimé, déplacé ou modifié dans cet audit.
- Les chemins de template sont des indices de classement, pas une preuve de provenance.
- Les chemins RIXE sont des indices de classement, pas une preuve d'auteur ou de titularité.
- Les external actors/objects ne peuvent pas être correctement classés sans analyser leurs références et leur map dans Unreal.

## Exposition du dépôt public — limite du statut « bloqué »

Le dépôt GitHub est public et ces 539 fichiers binaires restent présents dans son arbre Git. La valeur `BLOCKED_PENDING_VERIFICATION` du manifeste est un **statut de contrôle documentaire/CI uniquement** : elle n'empêche ni l'accès au dépôt, ni le clonage, ni le téléchargement des fichiers ou de leur historique. La validation CI vérifie que le statut de contrôle reste prudent ; elle ne met pas les assets à l'abri.

En conséquence, il ne faut pas décrire ces 539 fichiers comme techniquement privés ou inaccessibles. Leur exposition publique actuelle n'est pas, à elle seule, une conclusion juridique sur leur licéité, mais elle signifie que le risque d'accès/redistribution existe déjà tant que les droits ne sont pas établis. Cet audit ne modifie pas la visibilité du dépôt et ne supprime ni ne réécrit aucun binaire. Une décision distincte devra être prise sur l'exposition publique de chaque catégorie si sa provenance ne peut pas être justifiée.

## Décision de licence et de redistribution

Tous les éléments du manifeste portent actuellement :
- `license = UNASSIGNED_PENDING_VERIFICATION`
- `redistribution = BLOCKED_PENDING_VERIFICATION`
- `source_evidence = null`
- `rights_holder = null`

C'est volontaire : il serait incorrect d'appliquer PolyForm ou CC BY-NC à un fichier simplement parce qu'il se trouve dans un dossier RIXE. Il serait également incorrect de supposer qu'un fichier venant d'un template peut être redistribué sans démontrer qu'il est un « Example » couvert par la clause pertinente de l'EULA.

Les ressources acquises via Fab doivent être identifiées individuellement et rester sous le Fab EULA ainsi que la licence précise affichée sur la fiche ; les produits migrés de l'ancien UE Marketplace peuvent conserver leur licence historique. Le résumé Fab Standard permet l'intégration et la distribution commerciale d'un projet contenant l'asset, mais interdit sa redistribution comme ressource autonome ; le texte complet du Fab EULA prévaut. Les contenus acquis via Learn ou d'anciens canaux Quixel/Marketplace peuvent relever de l'Epic Content License Agreement ou des conditions en vigueur à la date d'acquisition. Ne pas appliquer automatiquement les règles d'un canal à un autre. Les contenus gratuits Megascans peuvent avoir des restrictions propres selon le programme et la date d'acquisition. Vérifier les conditions exactes de chaque élément.

## Preuves nécessaires pour débloquer un fichier

Pour chaque entrée du manifeste, renseigner et conserver :
1. le nom exact de l'asset / pack et sa page fournisseur ou sa source dans l'installation UE 5.8 ;
2. l'auteur / titulaire des droits et la date d'acquisition ou de création ;
3. la licence et sa version, ainsi que la preuve d'achat ou de téléchargement lorsque pertinente ;
4. les conditions de redistribution source, objet, modification et attribution ;
5. les dépendances référencées par l'asset, y compris textures, sons, polices, plugins et autres packs ;
6. la décision de licence RIXE éventuelle, uniquement si le titulaire possède réellement les droits nécessaires.

Un asset ne peut passer à `CLEARED` qu'après examen de ces preuves. Toute modification du binaire change son empreinte et oblige à réexaminer l'entrée. Le validateur CI compare les chemins, tailles et empreintes du manifeste afin qu'une nouvelle version ne récupère pas silencieusement l'ancienne clearance.

## Limites de cet audit

Le connecteur GitHub permet de lire les chemins et métadonnées des blobs, mais pas de charger ces paquets binaires dans Unreal Engine ni d'inspecter leur graphe de dépendances. Cet audit n'est donc **pas** une validation juridique finale ni une analyse interne des paquets. Il établit l'inventaire exact et empêche qu'une provenance inconnue soit présentée comme vérifiée.

## Sources officielles à recontrôler avant chaque release

- [Unreal Engine EULA](https://www.unrealengine.com/eula/unreal) — distingue Engine Code, Examples et Starter Content ; section 5(b) autorise la redistribution des Examples, mais il faut établir que chaque fichier relève réellement de cette définition.
- [Epic Content License Agreement](https://www.unrealengine.com/eula/content) — notamment les sections sur le partage de projets, la distribution source du contenu, les licences non compatibles et les conditions propres aux contenus gratuits.
- [Fab](https://www.fab.com/) — vérifier la licence affichée pour chaque produit acquis.

**Conclusion :** l'inventaire est exhaustif pour les 539 paquets Unreal présents dans l'arbre Git observé. Leur provenance et leurs droits restent individuellement à établir ; aucun ne doit être considéré comme juridiquement autorisé à la redistribution sur la seule base de son chemin.

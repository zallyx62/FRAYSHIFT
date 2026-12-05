# RIXE — décision Fab : utiliser uniquement des ressources gratuites
**Date de vérification :** 28 novembre 2026  
**Périmètre confirmé par le propriétaire :** télécharger des modèles 3D gratuits sur Fab et les utiliser dans RIXE. Aucun achat, aucune vente de ressources sur Fab.

## Décision opérationnelle

RIXE peut utiliser des modèles gratuits Fab. Pour chaque fiche, vérifier la licence affichée avant de télécharger et ne retenir que :

1. **Fab Standard — gratuit.** La licence Standard existe pour les produits gratuits comme pour les produits payants. Elle autorise l'intégration et la modification dans un projet, puis la distribution du projet avec la ressource intégrée. Elle interdit de redistribuer le modèle brut comme ressource autonome. Pour RIXE, conserver les sources Standard dans un stockage local privé, et ne pas les ajouter au dépôt GitHub public.
2. **Creative Commons Attribution (CC BY) — gratuit.** Cette licence permet la réutilisation et l'adaptation, sous réserve de respecter l'attribution et les autres conditions de la version affichée. Une ressource CC BY peut être suivie dans le dépôt public avec ses crédits et sa notice de licence. Ne pas lui appliquer PolyForm ou CC BY-NC.

Fab documente actuellement ces deux familles pour les ressources gratuites : CC BY et Standard. Standard peut donc être gratuit. Le fait qu'une ressource affiche un prix de zéro ne suffit pas à identifier ses droits : la licence précise de sa fiche reste déterminante.

## Ressources à éviter sans examen séparé

- Les fiches qui affichent encore l'ancienne licence UE Marketplace : les contenus migrés peuvent conserver les anciennes conditions et doivent être traités au cas par cas.
- Toute fiche ne montrant pas clairement Fab Standard ou CC BY.
- Toute ressource avec des conditions supplémentaires qui ne sont pas comprises, des éléments tiers incorporés ou des dépendances dont les droits ne sont pas établis.
- Ne pas supposer que « gratuit » signifie libre de droits, domaine public, CC0 ou autorisation de republier le modèle brut.

## Procédure de téléchargement

1. Sur Fab, appliquer le filtre Price > Free.
2. Ouvrir la fiche du modèle et localiser la licence exacte affichée.
3. Vérifier qu'il s'agit de Fab Standard ou CC BY, et relever le nom du produit, l'auteur/éditeur, l'URL de la fiche, la date de téléchargement, la version de licence et les éventuelles restrictions ou dépendances.
4. Accepter le contrat applicable. Epic précise que les produits gratuits sont accessibles après acceptation de l'EULA correspondante. Une fiche migrée sous l'ancienne licence UE Marketplace peut demander l'Epic Content License Agreement au lieu du Fab EULA.
5. Intégrer le modèle dans Unreal. Vérifier ses matériaux, textures, sons, animations et dépendances ; le nom du pack seul ne prouve pas que tous les fichiers qu'il contient ont le même régime.

## Organisation dans le dépôt RIXE

- Les sources brutes sous Fab Standard restent dans un dossier local privé, non suivi par Git : FabPrivate/ pour l'archive téléchargée et Content/FabPrivate/ pour les fichiers importés localement dans Unreal. Ces deux chemins sont ignorés par Git.
- Le build local peut utiliser les assets importés. Les autres contributeurs doivent obtenir eux-mêmes la ressource gratuite via Fab ou recevoir l'accès dans le cadre du projet selon les droits Standard.
- Pour les ressources CC BY, il est possible de versionner les fichiers sources si la fiche et les conditions du produit le permettent ; ajouter systématiquement le crédit, le lien vers la fiche, la licence exacte et les modifications réalisées dans THIRD_PARTY_NOTICES.md.
- Ne jamais faire passer un asset Fab Standard ou CC BY sous PolyForm Noncommercial ou CC BY-NC 4.0. Les licences RIXE ne s'appliquent qu'aux créations originales RIXE explicitement listées et dont les droits sont vérifiés.

## Unreal Engine EULA : portée exacte de la section 6(c)

La EULA Unreal distingue la « Licensed Technology » (Engine Code, Examples et Starter Content) du contenu mis à disposition par d'autres moyens. Elle précise expressément que les assets téléchargés depuis une marketplace opérée par Epic, Fab compris, ne font pas partie de la Licensed Technology et ne sont pas accordés sous cette EULA ; ils relèvent de leur propre licence de contenu.

La section 6(c) ne dit pas que toute licence non commerciale est interdite. Elle vise une licence qui imposerait directement ou indirectement que tout ou partie de la Licensed Technology Epic soit gouvernée par des conditions autres que l'EULA Unreal. Les exemples nommés sont GPL, LGPL (sauf l'exception de liaison dynamique indiquée) et CC BY-SA. PolyForm Noncommercial et CC BY-NC 4.0 ne sont pas nommées.

Cette absence ne constitue pas une approbation expresse d'Epic. La règle RIXE est donc de maintenir une séparation réelle : les composants Epic restent sous l'EULA Unreal, les ressources Fab restent sous Fab Standard ou CC BY, et seules les créations originales RIXE vérifiées reçoivent les licences RIXE. Ne jamais déclarer une ressource Fab sous une licence RIXE par simple inclusion dans le projet.

## Ce qu'Epic a publiquement précisé

Une réponse reproduite sur le forum officiel Epic en 2018 indique que l'équipe juridique d'Epic ne considérait pas CC BY comme une licence incompatible, car elle ne comporte pas les clauses « virales » de CC BY-SA. Cette réponse traite de CC BY uniquement ; elle ne tranche pas PolyForm Noncommercial ni CC BY-NC 4.0 et ne remplace pas l'EULA actuelle.

Pour RIXE, ce point renforce le choix des deux types actuellement proposés par Fab : Standard ou CC BY. Il ne faut toutefois pas transformer cette réponse historique limitée en approbation générale de toutes les licences Creative Commons.

## Inventaire des actifs Fab

Aucun asset Fab n'est actuellement identifié dans le manifeste des paquets Unreal de RIXE (547 paquets au 4 décembre 2026, tous classés ; 539 à la date de cette décision). Cet énoncé est limité aux chemins et empreintes disponibles dans le manifeste ; les nouveaux téléchargements doivent être ajoutés au registre individuellement.

Pour chaque nouvel asset, consigner au minimum :
- nom du produit et de l'éditeur ;
- URL exacte de la fiche Fab ;
- date d'obtention et version de licence acceptée ;
- licence exacte : Fab Standard ou CC BY ;
- fichiers intégrés et dépendances ;
- pour CC BY : auteur, attribution demandée, lien de licence et modifications ;
- emplacement local du fichier source et décision de suivi Git.

## Sources Epic officielles vérifiées le 28 novembre 2026

- Unreal Engine EULA : https://www.unrealengine.com/eula/unreal
- Fab EULA / résumé Fab Standard : https://www.fab.com/eula
- Licences et tarification Fab : https://dev.epicgames.com/documentation/fr-fr/fab/licenses-and-pricing-in-fab
- Documentation Fab : https://dev.epicgames.com/documentation/fr-fr/fab/fab-documentation
- Télécharger les produits gratuits : https://dev.epicgames.com/documentation/en-us/fab/purchasing-and-downloading-assets-in-fab
- Contenu gratuit Epic sur Fab : https://dev.epicgames.com/documentation/unreal-engine/free-epic-games-content-for-unreal-engine?lang=en-US
- Réponse publique historique d'Epic sur CC BY : https://forums.unrealengine.com/t/licensing-and-eula-of-engine/108354

Cette décision donne une procédure pratique pour utiliser des modèles gratuits. Les paquets historiques ont depuis été classés (décision du propriétaire du 1er décembre 2026, `ASSET_PROVENANCE_AUDIT.md`) ; la présente décision ne démontre pas à elle seule la provenance d'un asset.

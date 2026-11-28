## 25. Audit de licence Unreal Engine / Epic — contrôle bloquant avant distribution

### Constat actualisé au 28 novembre 2026

- Le code/source logiciel original RIXE identifié dans `THIRD_PARTY_NOTICES.md` est couvert par la **PolyForm Noncommercial License 1.0.0** (fichier `LICENSE`).
- Les créations artistiques et la documentation RIXE originales identifiées dans `THIRD_PARTY_NOTICES.md` sont couvertes par **Creative Commons Attribution-NonCommercial 4.0 International (CC BY-NC 4.0)** (fichier `LICENSE-ARTWORK.md`).
- Les deux licences accordent des droits non commerciaux et ne confèrent pas aux utilisateurs de droits commerciaux. Ce régime est source-available, pas OSI open source. Le titulaire peut accorder une licence commerciale distincte pour les seuls droits qu'il possède ou contrôle.
- La distinction est fondée sur le fait que PolyForm se définit comme une licence pour le « software », tandis que Creative Commons recommande les licences logicielles pour le code et reconnaît l'usage de CC pour les éléments artistiques distincts (art de jeu, musique) et la documentation. Les fichiers mixtes restent exclus jusqu'à classification.
- Le projet utilise Unreal Engine 5.8 et déclare plusieurs plugins dans `fps.uproject`. Chaque plugin doit être vérifié selon son origine, sa version, sa licence et ses modules Editor/Runtime.
- L'EULA Unreal définit les « Examples » comme le code, l'art et les autres ressources fournis dans les dossiers Samples et Templates de l'installation (§1). Son §5(b) autorise la redistribution des Examples, y compris modifiés, en source ou objet à tout tiers.
- Le dépôt indique partir du modèle officiel « First Person / Arena Shooter », mais la seule mention de ce modèle ne prouve pas que chaque fichier présent, notamment les ressources sous `Content/Characters`, `Content/Weapons`, `Content/Variant_Shooter`, `Content/__ExternalActors__` et `Content/__ExternalObjects__`, provienne exactement des dossiers Samples/Templates. Il faut établir cette provenance fichier par fichier ou par lot homogène.
- L'EULA §1 exclut explicitement les assets téléchargés depuis une marketplace opérée par Epic, y compris Fab, de la définition de Licensed Technology ; ils restent sous leur propre licence de contenu.
- L'EULA §6(c) ne pose pas une interdiction générale de tout contenu non commercial. Elle vise les licences qui imposeraient que la Licensed Technology Epic soit gouvernée par d'autres conditions. Elle cite GPL, LGPL (sauf simple liaison dynamique d'une bibliothèque partagée) et CC BY-SA. PolyForm Noncommercial et CC BY-NC 4.0 ne sont pas nommées : cela n'est ni une approbation expresse ni une interdiction nominative.
- Les contenus acquis via l'ancien UE Marketplace, Learn ou certains canaux Quixel peuvent relever de l'Epic Content License Agreement et de leurs conditions historiques. Les fiches Fab actuelles affichant Fab Standard ou CC BY relèvent plutôt du Fab EULA et de la licence indiquée sur la fiche ; ne pas appliquer automatiquement les règles d'un ancien canal à une ressource Fab actuelle.
- Fab documente deux licences pour les ressources gratuites : Fab Standard (disponible gratuitement ou payante) et Creative Commons Attribution (CC BY). La licence exacte affichée sur chaque fiche est déterminante ; un prix nul ne signifie pas une absence de conditions.
- Fab Standard autorise l'intégration de l'asset dans un projet et la distribution du projet dans les limites du Fab EULA, mais interdit de redistribuer le modèle brut sur une base autonome. Le résumé public est non contraignant ; le texte complet du Fab EULA prévaut.
- CC BY autorise la réutilisation et l'adaptation sous réserve de l'attribution et de la version affichée. Conserver l'auteur, le titre, l'URL, la licence et les modifications. Ne pas placer cet asset sous PolyForm ou CC BY-NC.
- Les fiches migrées de l'ancien UE Marketplace peuvent afficher l'ancienne licence UE Marketplace et relever de l'Epic Content License Agreement. Les éviter sauf examen distinct de la licence historique.
- Périmètre propriétaire : uniquement des modèles 3D gratuits Fab sous Fab Standard ou CC BY ; aucun achat payant, aucune vente d'assets. Garder les sources Standard dans les dossiers locaux privés ignorés par Git ; inscrire les ressources CC BY dans les notices si elles sont suivies dans le dépôt. Voir FAB_UNREAL_LICENSE_DECISION_2026-11-28.md.

### Architecture de licence retenue

1. Garder PolyForm Noncommercial 1.0.0 pour le logiciel/source code RIXE original, dans le périmètre strict de `THIRD_PARTY_NOTICES.md`.
2. Garder CC BY-NC 4.0 pour les œuvres artistiques et la documentation écrite RIXE originales, dans le périmètre strict de `THIRD_PARTY_NOTICES.md`.
3. Garder les fichiers Epic sous les conditions Epic, sans les placer sous une licence RIXE ni prétendre en détenir les droits.
4. Garder les contenus tiers sous leurs licences respectives ; ne pas publier les fichiers sources bruts de contenus dont la licence l'interdit.
5. Pour une build de jeu, distribuer la technologie Epic dans les formats autorisés, avec les conditions utilisateur et crédits requis.
6. Pour chaque modèle Fab gratuit, vérifier la licence affichée, conserver la preuve de téléchargement et les dépendances ; Standard reste local/privé à la source, CC BY reçoit son attribution. La documentation détaille ce processus dans FAB_UNREAL_LICENSE_DECISION_2026-11-28.md.
7. Pour les contributeurs, exiger un accord distinct signé avant d'inclure leur travail dans la version officielle/commerciale ; une PR ne transfère pas automatiquement les droits.

### Contrôles à terminer

- [ ] Prouver la provenance de chaque lot de fichiers du modèle First Person / Arena Shooter installé avec Unreal 5.8.
- [ ] Distinguer les « Examples » (§5(b)) du Starter Content et de toute ressource Epic/Fab issue d'autres canaux.
- [ ] Vérifier chaque actif sous PolyForm et CC BY-NC, les polices, sons, textures, animations et fichiers importés.
- [ ] Auditer les cinq plugins activés dans `fps.uproject`, leur licence et leur inclusion éventuelle dans un package.
- [ ] Vérifier les dépendances Python et les licences avant leur éventuelle redistribution avec les outils.
- [ ] Faire vérifier le package final : formats d'actifs Epic, avis, crédits et EULA utilisateur final.
- [ ] Pour chaque asset Fab gratuit, conserver la fiche, l'URL, la licence exacte, l'auteur, la date d'obtention et les dépendances.
- [ ] Faire vérifier par un juriste la combinaison réelle des licences RIXE et de l'EULA §6(c) avant clearance définitive de la build.
- [ ] Faire préparer/revoir un accord de contribution conforme au droit applicable ; auditer les contributions déjà intégrées.
- [ ] Refaire les vérifications au moment de chaque publication.

### Conclusion

La séparation entre le logiciel RIXE (PolyForm), les œuvres artistiques/documentaires (CC BY-NC) et la technologie Epic (conditions Epic) est une architecture plus claire. Creative Commons précise que CC convient aux œuvres artistiques séparées comme les graphismes et musiques de jeux, mais déconseille son usage pour les logiciels. Toutefois, la provenance des fichiers et la compatibilité de la combinaison réelle ne sont pas entièrement démontrées ; aucune de ces licences n'est nommée par Epic comme licence approuvée. Le projet ne peut donc pas être déclaré définitivement « sans risque juridique » à ce stade. La règle Fab pratique est désormais définie : uniquement des modèles gratuits sous Fab Standard ou CC BY, sans achat ni vente ; sources Standard hors dépôt public, attributions CC BY conservées. Ne pas annoncer une build publique ou commerciale comme validée avant la clôture des contrôles.

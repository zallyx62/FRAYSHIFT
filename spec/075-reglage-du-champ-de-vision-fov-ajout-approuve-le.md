## 75. Réglage du champ de vision (FOV) — ajout approuvé le 27 novembre 2026

### 75.1 Réglage
- Ajouter dans les paramètres un curseur de champ de vision avec aperçu immédiat, valeur par défaut et bouton de réinitialisation.
- Valeur minimale actuelle : 70 et valeur par défaut : 70 (choix de configuration retenu le 28 novembre 2026, à confirmer après tests de confort et de lisibilité). Valeur maximale : 120 (décision du propriétaire).
- Définir et documenter clairement la mesure utilisée (champ horizontal, comme dans Unreal). Adapter automatiquement le rendu aux ratios d'écran, y compris 16:10 et ultralarges (sections 16, 72.2 et 73.3).

### 75.2 Équité
- Le plafond de 120 s'applique à toutes les plateformes, tous les modes et toutes les playlists, y compris classées.
- Le FOV ne change ni les hitboxes, ni la visibilité serveur, ni les règles de tir : seul le rendu local change. Vérifier qu'aucune valeur ne permet de voir à travers un décor ou d'obtenir une information cachée.
- Prévoir que le zoom de visée (ADS) soit défini de façon cohérente avec le FOV choisi et que la sensibilité reste prévisible (section 32).
- Le FOV des armes vues à la première personne peut être réglé séparément dans les limites de lisibilité ; il ne doit pas masquer la visée ni la zone d'impact.

### 75.3 Confort
- Proposer une option de réduction du balancement de caméra (head bob) et des effets de mouvement, complétant les options d'accessibilité (sections 22 et 30). Cette option ne doit pas modifier la simulation.
- Signaler discrètement l'impact possible d'un FOV élevé sur les performances, et vérifier le comportement sur le préréglage Steam Deck.

### 75.4 Critères d'acceptation
- Valeurs 120 et minimale testées sur plusieurs ratios d'écran, avec et sans ADS ; la valeur est enregistrée et rechargée.
- Aucun gain de visibilité hors champ normal démontré ; limites et résultats consignés dans `SUIVI_PHASES_RIXE.md`.


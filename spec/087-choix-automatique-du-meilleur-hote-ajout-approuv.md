## 87. Choix automatique du meilleur hôte — ajout approuvé le 28 novembre 2026

Pour les parties hébergées par un joueur, désigner automatiquement l'hôte le plus adapté parmi les joueurs du lobby, au lieu de laisser le hasard ou le créateur du salon décider. Cette section complète la documentation du NAT, du pare-feu et de l'avantage de l'hôte (section 5) et l'étude de la migration d'hôte ; elle ne promet pas la migration d'hôte.

### 87.1 Mesure et sélection
- Avant le lancement d'une partie, mesurer pour chaque candidat à l'hébergement : latence, gigue, pertes, vers chacun des autres joueurs, ainsi que le type de connexion (accessibilité réseau, NAT) et la stabilité récente.
- Tenir compte de l'appareil : écarter ou pénaliser un hôte sur batterie, en veille agressive ou sur un matériel dont les performances sont insuffisantes (sections 8 et 73).
- Calculer un score déterministe et documenté ; choisir l'hôte qui offre la meilleure expérience à l'ensemble des joueurs, pas à un seul, et non un hôte qui avantage une équipe.
- Réévaluer avant le début de la partie, jamais en plein match. Prévoir une solution de secours si aucun candidat n'est acceptable : message clair au lieu d'une partie injouable (section 61).

### 87.2 Choix et confidentialité
- Option « Ne jamais être hôte », respectée sans pénalité. Le consentement à héberger est explicite.
- L'adresse réseau d'un joueur n'est exposée qu'à ce que l'hébergement impose, jamais affichée ni enregistrée de façon visible (section 27.7).
- Afficher l'hôte retenu et la qualité de connexion, sans exposer de données privées.
- Ne pas favoriser durablement les mêmes joueurs : répartir l'hébergement lorsque plusieurs candidats sont équivalents.

### 87.3 Équité et intégrité
- Rester conforme aux limites d'intégrité d'un hôte joueur (section 5) : l'autorité des règles ne passe pas aux clients et l'hôte ne peut s'accorder aucun avantage. Ne pas présenter un hôte joueur comme équivalent à un serveur dédié indépendant.
- Respecter les règles des sections 17 et 38 pour les parties dont les résultats comptent.

### 87.4 Critères d'acceptation
- Plusieurs clients sur des machines et réseaux distincts, avec NAT, latences et pertes variées : l'hôte retenu offre mesurablement la meilleure expérience globale par rapport à une désignation aléatoire.
- Option « Ne jamais être hôte » et solution de secours testées. Résultats et limites consignés dans `SUIVI_PHASES_RIXE.md`.


## 73. Compatibilité Steam Deck — ajout approuvé le 27 novembre 2026

RIXE doit être jouable confortablement sur Steam Deck. Cette compatibilité ne modifie ni les règles, ni les armes, ni les cartes, ni la simulation serveur : elle ne doit donner aucun avantage ni aucun désavantage de gameplay (section 16).

### 73.1 Voie technique et budget
- Voie initiale : le client Windows exécuté via Proton, ajouté comme jeu non-Steam, sans frais. Étudier ensuite une build Linux native, conformément à la section 16 (étape 4).
- Ne pas engager de frais de publication sur la boutique Steam ni aucune dépense sans accord explicite préalable (budget 0 €, sections 13 et 27.8). Vérifier la compatibilité de la licence du dépôt et des contenus Epic avec toute distribution sur cette boutique (sections 14 et 25).
- Ne jamais afficher ni revendiquer un label de compatibilité Steam Deck avant des tests sur matériel réel.

### 73.2 Commandes
- Prise en charge de la manette intégrée, de Steam Input, du gyroscope et des pads tactiles, avec une disposition de commandes par défaut fournie et modifiable.
- Appliquer les mêmes limites d'aide à la visée et d'équité entre périphériques que pour les autres manettes (sections 16 et 32). Le gyroscope et les pads ne doivent pas contourner ces limites.
- Toutes les actions disponibles au clavier et à la souris doivent rester accessibles à la manette, y compris le chat, la roue de communication et les pings.

### 73.3 Interface
- Interface lisible et utilisable en environ 1280×800 (écran de 7 à 7,4 pouces) : tailles de texte, marqueurs et HUD vérifiés à distance de jeu portable.
- Menus entièrement navigables à la manette, avec clavier virtuel pour la saisie de texte.
- Profil d'interface « Steam Deck » sélectionné automatiquement lorsqu'il est détecté, avec possibilité de le changer.

### 73.4 Performances et autonomie
- Ne pas créer un septième préréglage prédéfini : conserver les six préréglages et le mode Personnalisé de la section 30. Proposer un profil de réglages recommandé « Steam Deck » enregistrable parmi les profils personnalisés nommés, modifiable par le joueur et sélectionnable automatiquement à la détection du matériel si celui-ci le souhaite.
- Proposer un plafond d'images par seconde et un mode économie de batterie. Ces réglages ne modifient pas la simulation compétitive.
- Mesurer images par seconde, stabilité, température et autonomie sur matériel réel, et publier les résultats sans les surévaluer.

### 73.5 Mise en veille et réseau
- Après une mise en veille ou une perte de connexion, reprendre proprement : reconnexion à la partie ou retour au lobby, sans état incohérent ni pénalité injuste.
- Vérifier le fonctionnement d'EOS, du chat vocal et de la protection anti-triche sous Proton/Linux. Documenter toute limite ; ne pas affaiblir la protection pour contourner une incompatibilité.

### 73.6 Critères d'acceptation
- Une session complète (lobby, partie, retour au lobby) est jouée sur un Steam Deck réel, avec preuves et limites enregistrées dans `SUIVI_PHASES_RIXE.md`.
- Tout élément non testé est marqué « non exécuté / non vérifié » avec la raison.
- Cette section ne devient un jalon qu'après la première build Windows jouable (section 24) et ne bloque aucun jalon antérieur.


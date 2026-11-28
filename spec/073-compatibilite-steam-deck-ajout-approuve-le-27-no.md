## 73. Compatibilité Steam Deck — ajout approuvé le 27 novembre 2026

RIXE doit être réellement jouable sur un Steam Deck physique. L'objectif est de pouvoir lancer le jeu et jouer à une session complète avec les commandes intégrées ; un simple préréglage graphique ou la présence de fichiers de configuration Linux ne suffit pas. Le PC Windows reste la plateforme principale et la première priorité de livraison (section 16). La compatibilité Steam Deck relève de la phase 8 : elle ne commence qu'après la validation formelle de la version PC terminée en phase 7. La première build Windows jouable est un prérequis, mais ne suffit pas à déclencher cette étape.

### 73.1 Voie technique et budget
- Voie initiale : utiliser le client Windows de RIXE via Proton sur SteamOS, en l'ajoutant comme jeu non-Steam. Cette voie vise la compatibilité pour jouer sur l'appareil ; elle ne nécessite pas, à ce stade, une publication ou une vente sur la boutique Steam.
- Étudier ensuite une build Linux native seulement si elle apporte un bénéfice mesuré et reste compatible avec le budget de 0 € (section 16).
- Ne pas engager de frais de publication sur la boutique Steam ni aucune dépense sans accord explicite préalable (sections 13 et 27.8). Vérifier la compatibilité de la licence du dépôt et des contenus Epic avant toute distribution sur cette boutique (sections 14 et 25).
- Ne jamais afficher ni revendiquer un label de compatibilité Steam Deck avant des tests sur matériel réel.

### 73.2 Commandes
- Prise en charge de la manette intégrée, de Steam Input, du gyroscope et des pads tactiles, avec une disposition de commandes par défaut fournie et modifiable.
- Appliquer les mêmes limites d'aide à la visée et d'équité entre périphériques que pour les autres manettes (sections 16 et 32). Le gyroscope et les pads ne doivent pas contourner ces limites.
- Toutes les actions essentielles disponibles au clavier et à la souris doivent rester accessibles à la manette, y compris les menus, le chat, la roue de communication et les pings. Prévoir un clavier virtuel pour les champs de saisie.
- Vérifier les icônes, invites et changements de glyphes pour qu'ils correspondent aux commandes réellement actives.

### 73.3 Interface
- Interface lisible et utilisable en environ 1280×800 (écran de 7 à 7,4 pouces) : tailles de texte, marqueurs et HUD vérifiés à distance de jeu portable.
- Menus entièrement navigables à la manette, sans étape obligatoire nécessitant une souris.
- Profil d'interface « Steam Deck » sélectionné automatiquement lorsqu'il est détecté, avec possibilité de le changer.
- Vérifier les proportions, zones de sécurité, fenêtres de confirmation, clavier virtuel et lisibilité en mode portable.

### 73.4 Performances et autonomie
- Ne pas créer un septième préréglage prédéfini : conserver les six préréglages et le mode Personnalisé de la section 30. Proposer un profil de réglages recommandé « Steam Deck » enregistrable parmi les profils personnalisés nommés, modifiable par le joueur et sélectionnable automatiquement à la détection du matériel si celui-ci le souhaite.
- Proposer un plafond d'images par seconde et un mode économie de batterie. Ces réglages ne modifient pas la simulation compétitive.
- Mesurer images par seconde, stabilité (dont 1 % low et temps de frame lorsque disponibles), température et autonomie sur matériel réel, et publier les résultats sans les surévaluer.
- Vérifier le chemin de rendu réellement utilisé sous Proton, les shaders, les pilotes et les éventuelles solutions de secours. Ne pas supposer qu'une configuration RHI ou une cible Linux déclarée garantit la compatibilité.

### 73.5 Mise en veille et réseau
- Après une mise en veille ou une perte de connexion, reprendre proprement : reconnexion à la partie ou retour au lobby, sans état incohérent ni pénalité injuste.
- Vérifier le fonctionnement d'EOS, du chat vocal et de la protection anti-triche sous Proton/Linux. Documenter toute limite ; ne pas affaiblir la protection pour contourner une incompatibilité.
- Vérifier aussi les installations, mises à jour et lancements répétés dans le parcours retenu, pas uniquement un lancement ponctuel depuis l'éditeur.

### 73.6 Critères d'acceptation
- Une session complète (installation/lancement, lobby, partie, commandes, retour au lobby et fermeture propre) est jouée sur un Steam Deck réel avec le client Windows via Proton ; consigner modèle, version SteamOS/Proton, build du jeu, paramètres, résultats et limites dans `SUIVI_PHASES_RIXE.md`.
- Tester les commandes intégrées sans clavier/souris externe pour les actions nécessaires au jeu normal.
- Tout élément non testé est marqué « non exécuté / non vérifié » avec la raison. Aucun label « Steam Deck compatible/Verified » n'est revendiqué sans les validations correspondantes.
- Cette section devient un jalon après la validation formelle de la version PC terminée (phase 7, section 12). Elle ne bloque aucun jalon PC antérieur.


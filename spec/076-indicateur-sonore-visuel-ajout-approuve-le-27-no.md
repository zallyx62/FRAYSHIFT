## 76. Indicateur sonore visuel — ajout approuvé le 27 novembre 2026

Afficher à l'écran la direction et l'intensité de certains sons importants, pour les joueurs sourds ou malentendants et pour les environnements bruyants ou sans casque.

Cet indicateur développe les indices visuels facultatifs déjà prévus par l'accessibilité (section 22.3). Il doit réutiliser le même système de réglages et de traitement audio-visuel, sans créer un second système d'indicateurs.

### 76.1 Fonctionnement
- Indicateur facultatif, réglable : activation, opacité, taille, position et catégories de sons concernées (pas, tirs, rechargements, explosions, interactions).
- Afficher une direction relative au joueur et une intensité ; il ne doit afficher aucune position exacte, aucun identifiant d'adversaire et aucune distance précise.
- Utiliser des formes et des couleurs lisibles pour les joueurs daltoniens, sans dépendre uniquement de la couleur (section 22).

### 76.2 Équité
- L'indicateur ne montre que ce que le personnage peut réellement entendre : mêmes seuils, mêmes atténuations, même occlusion que l'audio spatial (section 33). Il ne révèle rien à travers un mur au-delà de ce que le son permet déjà.
- Un son inaudible (arme silencieuse, trop lointain) ne s'affiche pas. L'indicateur ne doit jamais fournir plus d'information que l'audio.
- Disponible dans tous les modes, y compris classés, comme option d'accessibilité ouverte à tous ; désactivé par défaut.

### 76.3 Critères d'acceptation
- Comparer l'indicateur et l'audio pour chaque catégorie : aucun son affiché sans être audible, aucune fuite d'information.
- Mesurer le coût de performance et vérifier la lisibilité sur plusieurs résolutions, dont Steam Deck.


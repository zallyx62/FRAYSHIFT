## 89. Regarder la partie d'un ami — ajout approuvé le 28 novembre 2026

Permettre à un joueur d'observer en direct la partie d'un ami, par exemple en attendant une place, sans occuper un emplacement de joueur. Cette section s'appuie sur le mode diffusion et la protection contre le stream sniping (section 60) ; elle ne les remplace pas.

Cette observation en direct est distincte des replays après match (section 20), de la caméra de mort (section 36.3) et de l'observation des coéquipiers après élimination propre à certains modes. Elle doit réutiliser les contrôles de spectateur, de confidentialité et de délai déjà prévus.

### 89.1 Fonctionnement
- Chaque joueur règle qui peut le regarder : personne, ses amis ou son groupe. La valeur par défaut est la plus protectrice raisonnable, à décider par tests.
- Le spectateur voit la partie du point de vue de l'ami, sans caméra libre. Il peut demander à rejoindre dès qu'une place se libère, dans le respect des règles de remplissage (section 27.2).
- L'ami peut mettre fin à l'observation à tout moment. Les joueurs bloqués ne peuvent pas observer.

### 89.2 Équité et protection
- Dans les parties dont les résultats comptent, appliquer un délai d'affichage et des règles identiques à celles du mode diffusion afin d'empêcher un spectateur de transmettre des informations en direct aux joueurs (sections 38 et 60).
- Aucun canal de communication entre spectateurs et joueurs de la partie observée : ni texte, ni voix d'équipe. Les spectateurs communiquent entre eux seulement.
- Plafonner le nombre de spectateurs par partie selon la capacité de l'hôte et la bande passante ; ne jamais dégrader la partie des joueurs (sections 8 et 87).
- Ne montrer au spectateur que ce que voit l'ami, sans exposer de données privées (section 27.7).

### 89.3 Critères d'acceptation
- Invitation, observation, fin d'observation, place libérée, refus par réglage et blocage testés avec plusieurs comptes.
- Mesure de l'impact des spectateurs sur la bande passante et la latence des joueurs. Aucune information en avance sur le jeu transmise au spectateur dans les parties à enjeu.

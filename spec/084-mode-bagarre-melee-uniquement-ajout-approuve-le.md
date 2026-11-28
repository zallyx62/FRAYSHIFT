## 84. Mode Bagarre (mêlée uniquement) — ajout approuvé le 28 novembre 2026

Mode par équipes au corps à corps, en cohérence avec l'identité de RIXE. Il utilise les armes de mêlée de l'arsenal (sections 55 et 71) lorsqu'elles existent.

### 84.1 Règles
- Pas d'armes à distance. Équipes rouge et bleue, score d'élimination ou d'objectif simple, durée courte, selon la structure d'un mode par équipes existant.
- Déplacement rapide mais contrôlé : sprint, saut, glissade éventuelle (section 43), sans invulnérabilité ni avantage réseau.
- Fenêtres d'attaque, portée, temps de récupération et dégâts définis par des données équilibrables, sans coup instantané imparable. Une parade ou un blocage est étudié par tests, sans être obligatoire.
- Tir ami désactivé dans les modes standards (section 34.2).

### 84.2 Autorité serveur et réseau
- Le serveur valide les coups : portée, angle, timing et collisions. Les clients ne font que présenter et prédire visuellement dans des limites validées (section 16).
- Définir une tolérance de latence adaptée à la mêlée et une limite de ping pour protéger l'équité ; ne jamais présenter une estimation client comme preuve (section 27.6).
- Les bots suivent les mêmes règles.

### 84.3 Cartes et lisibilité
- Utiliser des cartes ou configurations alternatives à lignes de vue courtes (section 33.7). Retours visuels et sonores clairs pour les coups, les blocages et les éliminations.
- Aide à la visée limitée et uniforme entre périphériques (sections 16 et 32).

### 84.4 Critères d'acceptation
- Plusieurs clients à latences variées : aucun coup validé hors portée ou hors fenêtre, retour cohérent pour les deux joueurs, et mesures consignées dans `SUIVI_PHASES_RIXE.md`.


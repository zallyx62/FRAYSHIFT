## 82. Mode Peinture — conquête de surface — ajout approuvé le 28 novembre 2026

Deux équipes, rouge et bleue, couvrent la carte de leur couleur. À la fin du temps imparti, l'équipe qui contrôle le plus de surface gagne. Les armes conservent leurs dégâts et on élimine toujours les adversaires.

Le calcul repose sur la surface peignable contrôlée par chaque équipe, et non sur la capture de points fixes du mode Domination (section 51). Le contrôle territorial coloré ne doit pas créer un système de score parallèle.

### 82.1 Originalité et droits
- Le mode doit avoir une identité propre : pas de personnages, noms, visuels, sons, interface ni capacités reprises d'un autre jeu, notamment le déplacement dans la peinture.
- Faire examiner le mode dans l'audit de droits et le registre `LICENCE_DISTRIBUTION.md` (sections 14 et 25) avant toute distribution.

### 82.2 Règles
- Les impacts des armes peignent une petite zone ; des outils dédiés (grenade de peinture, tir de zone) couvrent plus de surface. Les armes classiques et leur équilibre restent inchangés.
- Seules les surfaces marquées comme peignables par la carte comptent. Seules les surfaces atteignables par les joueurs sont comptabilisées, pour éviter les exploits.
- Peindre sur une zone déjà peinte la remplace. Prévoir une limite de cadence pour éviter la saturation.
- Effets de la peinture, à mesurer par tests : légère vitesse en plus sur sa couleur, légère réduction sur la couleur adverse, rechargement plus rapide sur sa couleur. Aucune invulnérabilité ni cachette absolue.
- Égalité : prolongation selon la section 70.

### 82.3 Autorité serveur et réseau
- Le serveur décide de la surface couverte, à partir d'une grille grossière ou de cellules prédéfinies. Le rendu des traces est local et visuel.
- Mesurer la bande passante et le coût de réplication avant toute extension. Prévoir une solution dégradée si les limites sont dépassées.
- Les bots peignent selon les mêmes règles.

### 82.4 Cartes, lisibilité et accessibilité
- Prévoir au moins une carte ou une variante dédiée, planifiée après le lancement (sections 3 et 33.7).
- Peinture lisible en toutes conditions : motifs ou textures en plus de la couleur pour les daltoniens, contraste suffisant, pas de confusion avec les couleurs d'équipe de l'interface (sections 22 et 30).
- Tester sur Steam Deck et sur matériel modeste (section 73).

### 82.5 Ordre de réalisation
- Aucun développement avant la première build jouable (section 24) et la validation de l'autorité serveur (section 12, phase 3). Prototype d'abord sur une carte de test, avec comptage serveur sur grille.

### 82.6 Critères d'acceptation
- Un match de bout en bout avec calcul serveur, rendu cohérent chez tous les clients, absence d'exploit de comptage, et mesures de performance et de réseau consignées dans `SUIVI_PHASES_RIXE.md`.


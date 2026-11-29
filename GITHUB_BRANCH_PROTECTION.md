# RIXE — protection des branches GitHub

**État vérifié le 28 novembre 2026 : NON CONFIGURÉE côté GitHub.** Le champ `protected` des deux branches a été relu le 29 novembre 2026 : toujours `false` (les rulesets n'ont pas été relus ce jour-là).

L'API de lecture indique protected=false pour main et jeu-unreal, et l'API des rulesets retourne une liste vide. La connexion GitHub disponible dans cette session refuse l'accès aux endpoints d'administration (403 Resource not accessible by integration) et n'expose aucune action d'écriture pour les protections/rulesets. Les commits et workflows du dépôt ne peuvent pas activer à eux seuls une protection serveur GitHub. Ce fichier documente la configuration à appliquer ; il ne prétend pas l'avoir activée.

## Configuration recommandée

### 1. main — branche de développement de référence

Créer un ruleset de branche nommé Protect main, ciblant exactement main, avec enforcement Active :

- Require a pull request before merging.
- Required approvals : 0 pour éviter de bloquer le propriétaire unique ; augmenter à 1 si un second réviseur de confiance rejoint le projet.
- Require status checks to pass : Static checks and asset-generator smoke tests.
- Require branches to be up to date before merging.
- Require conversation resolution.
- Block force pushes.
- Restrict deletions.
- Ne pas autoriser de bypass général. Si un bypass administrateur est choisi, le documenter explicitement et ne pas le présenter comme une protection sans exception.

Le but est d'empêcher les pushes directs accidentels tout en permettant au propriétaire de fusionner ses propres PR une fois la CI verte.

### 2. jeu-unreal — miroir automatique de main

Cette branche est un miroir, pas une branche de développement. Le workflow .github/workflows/sync-mirror.yml la met à jour avec GITHUB_TOKEN après chaque push sur main.

- Block force pushes et deletions.
- Ne pas exiger une PR pour les mises à jour du miroir : cela casserait le workflow de synchronisation.
- Si une règle restreint les mises à jour, autoriser explicitement l'application GitHub Actions utilisée par le workflow à mettre à jour le miroir ; ne pas ouvrir les écritures à tous les contributeurs.
- Conserver la validation automatique sur jeu-unreal après synchronisation.

## Procédure d'activation

1. Ouvrir le dépôt GitHub zallyx62/FRAYSHIFT (anciennement `fps-`).
2. Aller dans Settings → Rules → Rulesets.
3. Créer et activer le ruleset Protect main avec les exigences ci-dessus.
4. Créer le ruleset distinct du miroir Protect jeu-unreal.
5. Vérifier que le workflow Keep jeu-unreal synchronized with main peut toujours pousser avec GITHUB_TOKEN.
6. Vérifier dans Settings → Branches / Rulesets que les deux règles sont actives.
7. Vérifier que l'API retourne protected=true pour les branches protégées ou que le ruleset cible effectivement les deux branches.

Ne pas activer une règle Require pull request sur jeu-unreal sans configurer un bypass limité à GitHub Actions : le miroir ne pourrait plus avancer.

## État de contrôle

| Branche | État observé | Protection requise |
|---|---|---|
| main | protected=false ; aucun ruleset actif | PR obligatoire, CI obligatoire, conversation résolue, force-push et suppression interdits |
| jeu-unreal | protected=false ; aucun ruleset actif | force-push et suppression interdits ; synchronisation GitHub Actions autorisée |

**Action restante :** appliquer ces rulesets dans les paramètres administratifs du dépôt. Le contenu du dépôt ne peut pas activer cette protection à distance avec les permissions de l'intégration actuellement disponible.

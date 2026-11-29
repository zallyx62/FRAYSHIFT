# RIXE — protection des branches GitHub

**État vérifié le 29 novembre 2026 : NON ACTIVÉE côté GitHub.** `protected=false` pour `main` et `jeu-unreal`, aucun ruleset actif. Les fichiers de rulesets prêts à importer sont dans [`.github/rulesets/`](.github/rulesets/README.md) ; il reste à les importer manuellement dans les paramètres du dépôt.

La connexion GitHub utilisée par les assistants refuse l'accès aux endpoints d'administration (403 Resource not accessible by integration). Les commits et workflows du dépôt ne peuvent pas activer à eux seuls une protection serveur. Ce fichier ne prétend donc pas qu'elle est active.

## Procédure rapide (import)

1. Ouvrir zallyx62/FRAYSHIFT → Settings → Rules → Rulesets.
2. New ruleset → Import a ruleset, puis importer successivement :
   - `.github/rulesets/protect-main.json`
   - `.github/rulesets/protect-jeu-unreal.json`
   - `.github/rulesets/protect-tags.json`
3. Vérifier que les trois rulesets sont `Active`.
4. Lancer le workflow `Keep jeu-unreal synchronized with main` pour confirmer que le miroir peut toujours avancer.
5. Settings → Code security : activer Secret scanning, Push protection, Dependabot alerts et Private vulnerability reporting.
6. Mettre à jour la section « État de contrôle » ci-dessous.

## Configuration appliquée par les fichiers

### main

- Pull request obligatoire (0 approbation requise, propriétaire unique).
- Check obligatoire : `Static checks and asset-generator smoke tests`, branche à jour avant fusion.
- Conversations résolues avant fusion.
- Force-push et suppression interdits.
- Aucun bypass.
- Ne pas activer la revue obligatoire des Code Owners tant qu'il n'y a qu'un propriétaire : il ne peut pas approuver sa propre PR.

### jeu-unreal — miroir automatique de main

- Force-push et suppression interdits.
- Aucune règle PR : `.github/workflows/sync-mirror.yml` pousse en fast-forward avec `GITHUB_TOKEN`, ce qui reste autorisé.
- Ne pas ajouter de règle PR sans bypass limité à GitHub Actions, sinon le miroir ne pourrait plus avancer.

### Tags

- Suppression, modification et force-push interdits.

## État de contrôle

| Cible | État observé le 29/11/2026 | Après import |
|---|---|---|
| main | protected=false ; aucun ruleset | PR + CI obligatoires, conversations résolues, force-push et suppression interdits |
| jeu-unreal | protected=false ; aucun ruleset ; synchronisée avec main | force-push et suppression interdits ; miroir Actions autorisé |
| tags | non protégés | suppression et modification interdites |

**Action restante :** importer les trois rulesets et activer les options Code security dans Settings.

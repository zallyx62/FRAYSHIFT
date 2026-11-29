# Rulesets GitHub à importer

Trois fichiers prêts à importer : Settings → Rules → Rulesets → New ruleset → Import a ruleset.

| Fichier | Effet |
|---|---|
| `protect-main.json` | PR obligatoire (0 approbation), CI `Static checks and asset-generator smoke tests` obligatoire et à jour, conversations résolues, force-push et suppression interdits |
| `protect-jeu-unreal.json` | force-push et suppression interdits ; le miroir peut avancer en fast-forward avec `GITHUB_TOKEN` |
| `protect-tags.json` | tags non supprimables, non modifiables, sans force-push |

Notes :

- Aucun bypass n'est défini : même le propriétaire doit passer par une PR sur `main`.
- Ne pas activer la revue obligatoire des Code Owners : avec un seul propriétaire, tu ne peux pas approuver ta propre PR et `main` serait bloquée. `CODEOWNERS` sert alors de documentation et sert d'appui si un réviseur rejoint le projet.
- Ne pas ajouter de règle PR sur `jeu-unreal` : le workflow `sync-mirror.yml` pousse directement dessus.
- Le nom du check exigé doit rester identique au nom du job dans `validate.yml`.
- Après import, vérifier que les trois rulesets sont `Active`, puis lancer `Keep jeu-unreal synchronized with main` pour confirmer que le miroir fonctionne.
- Penser aussi à activer Settings → Code security : Secret scanning, Push protection, Dependabot alerts et Private vulnerability reporting (non configurables via fichier).

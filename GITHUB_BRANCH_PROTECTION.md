# RIXE — protection des branches GitHub

**État vérifié le 29 novembre 2026 : ACTIVE pour `main` et `jeu-unreal`.** L'API de lecture retourne `protected=true` pour les deux branches. Les rulesets viennent des fichiers de [`.github/rulesets/`](.github/rulesets/README.md), importés manuellement dans les paramètres du dépôt.

Non vérifié depuis le dépôt (la connexion des assistants n'a pas accès aux endpoints d'administration) : le ruleset des tags, les options Code security (Secret scanning, Push protection, Dependabot alerts, Private vulnerability reporting) et le bon fonctionnement du miroir après activation. À contrôler dans Settings.

## Configuration appliquée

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

- Suppression, modification et force-push interdits (`.github/rulesets/protect-tags.json`).

## Contrôles à faire après un changement de règle

1. Lancer le workflow `Keep jeu-unreal synchronized with main` : il doit rester vert.
2. Vérifier dans Settings → Rules → Rulesets que les rulesets sont `Active`.
3. Vérifier que `protected=true` pour `main` et `jeu-unreal`.

## État de contrôle

| Cible | État observé le 29/11/2026 |
|---|---|
| main | protected=true |
| jeu-unreal | protected=true ; synchronisée avec main (SHA identiques ; à revérifier après chaque fusion) |
| tags | non vérifiable via l'API disponible |
| Code security | non vérifiable via l'API disponible |

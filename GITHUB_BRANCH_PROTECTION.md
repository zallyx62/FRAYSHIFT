# FRAYSHIFT — protection des branches GitHub

**Dernière vérification : 5 décembre 2026.** L'API du dépôt confirme que les deux branches principales sont protégées et que les trois rulesets sont actifs.

## État actuel

| Cible | État observé |
|---|---|
| main | Protégée ; pull request obligatoire ; contrôle CI obligatoire ; force-push et suppression interdits |
| jeu-unreal | Protégée contre le force-push et la suppression ; miroir automatique de main |
| Tags | Ruleset actif interdisant suppression, modification et force-push |

Rulesets actifs vérifiés dans GitHub :

- Protect main
- Protect jeu-unreal
- Protect tags

Têtes de branches au moment du contrôle :

- main : 15a9d19d609f1adf5832029cd29ef8c3594972fe
- jeu-unreal : même SHA ; miroir synchronisé

## Règles de la branche main

- Toute modification passe par une pull request.
- Aucune approbation n'est exigée actuellement, car le dépôt n'a qu'un seul propriétaire.
- Contrôle obligatoire : Static checks and asset-generator smoke tests.
- La branche doit être à jour avant la fusion.
- Les conversations de revue doivent être résolues.
- Le force-push et la suppression de la branche sont interdits.
- Aucun acteur de contournement n'est configuré.

## Règles de la branche miroir jeu-unreal

jeu-unreal n'est pas une branche de développement. Le workflow sync-mirror.yml la met à jour par avance rapide après une modification de main, puis déclenche la validation du dépôt sur le miroir.

Ne pas ajouter d'obligation de pull request à cette branche sans repenser et tester les autorisations spécifiques permettant au workflow de la mettre à jour.

## Paramètres de sécurité non vérifiés

L'intégration GitHub disponible ne permet pas de confirmer l'état de Secret Scanning, Push Protection, Dependabot alerts ou Private vulnerability reporting. Cela signifie **non vérifié**, et non désactivé. Contrôler ces options dans GitHub : **Settings → Code security and analysis**.

## Contrôles après modification des règles

1. Vérifier que les trois rulesets affichent **Active** dans **Settings → Rules → Rulesets**.
2. Vérifier que main et jeu-unreal restent protégées.
3. Lancer **Keep jeu-unreal synchronized with main** et confirmer que les deux SHA correspondent.
4. Vérifier que le contrôle obligatoire conserve exactement le nom défini dans .github/workflows/validate.yml.

Les définitions des règles sont stockées dans [.github/rulesets/](.github/rulesets/README.md). Leur présence dans Git ne suffit pas à les appliquer : les réglages actifs dans GitHub restent la référence.

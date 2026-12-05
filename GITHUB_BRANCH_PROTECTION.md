# FRAYSHIFT — GitHub branch protection

**Last verified: 5 December 2026.** The repository API currently reports the two branches as protected, and all three repository rulesets are active.

## Current state

| Target | Observed state |
|---|---|
| \`main\` | Protected; pull request required; static CI check required; force-push and deletion prohibited |
| \`jeu-unreal\` | Protected against force-push and deletion; automatic fast-forward mirror of \`main\` |
| Tags | Active ruleset prohibits deletion, updates and non-fast-forward changes |

Active rulesets, verified from GitHub:

- \`Protect main\` — active
- \`Protect jeu-unreal\` — active
- \`Protect tags\` — active

Current branch heads at the time of this check:

- \`main\`: \`15a9d19d609f1adf5832029cd29ef8c3594972fe\`
- \`jeu-unreal\`: same SHA; mirror synchronized

## Main branch rules

- Changes must go through a pull request.
- No approval is required because the repository currently has a single owner.
- Required status check: \`Static checks and asset-generator smoke tests\`.
- The branch must be up to date before merging.
- Review conversations must be resolved.
- Force-push and branch deletion are prohibited.
- No bypass actor is configured.

## Mirror branch rules

\`jeu-unreal\` is not a development branch. The \`sync-mirror.yml\` workflow advances it by fast-forward after a change to \`main\`, then dispatches repository validation against the mirror. Do not add a pull-request requirement to this branch unless the workflow's narrowly scoped permission to update it is deliberately redesigned and tested.

## Security settings not verified here

The repository connector does not expose the settings needed to confirm the current state of Secret Scanning, Push Protection, Dependabot alerts or private vulnerability reporting. This is **unverified**, not a claim that those features are disabled. Check them in GitHub **Settings → Code security and analysis**.

## Recheck after changing rules

1. Confirm all three rulesets show **Active** in **Settings → Rules → Rulesets**.
2. Check that \`main\` and \`jeu-unreal\` remain protected.
3. Run **Keep jeu-unreal synchronized with main** and confirm the two branch SHAs match.
4. Confirm the required validation check still has the exact name configured in \`.github/workflows/validate.yml\`.

The repository rule definitions are stored in [\`.github/rulesets/\`](.github/rulesets/README.md). Their presence in Git does not by itself apply them; the live GitHub settings remain authoritative.

# RIXE — Claude Code Instructions

Agent workflow only, not the product specification. Keep this file short: details live in the documents below, read on demand.

## 1. Sources of truth (read on topic match only: grep first, then line ranges)

- `spec/INDEX.md` and `spec/*.md`: authoritative approved features, decisions, exclusions, dependencies, priorities, roadmap and acceptance criteria. Grep the INDEX for the task, then read the complete relevant section files and their dependencies. `CAHIER_DES_CHARGES_RIXE.md` is a generated mirror: never read or edit it. After editing `spec/`, run `python Tools/split_spec.py join` then `python Tools/split_spec.py check` before committing.
- `ROADMAP.md`: phase summary. `SUIVI_PHASES_RIXE.md`: verified progress, evidence, blockers (183 KB: never read in full, grep the current phase).
- `UNREAL.md`: technical state actually observed in Unreal; read for implementation work.
- `DECISIONS_GAMEPLAY_2026-11-25.md`: approved gameplay decisions and provisional tuning (combat, scoring, sprint, ADS, respawn).
- `DECISIONS_SETTINGS_LICENSE_2026-11-28.md`: FOV, graphics presets, health policy, content/cosmetic parity (amended 1 Dec 2026 for paid cosmetic skins) and licence scope.
- `COMMERCIAL_COSMETICS_PLAN_2026-12-01.md`: monetisation, cosmetics, commercial distribution.
- Licences and provenance, for licence/asset/release tasks only: `LICENSE`, `LICENSE-ARTWORK.md`, `LICENCE_DISTRIBUTION.md`, `THIRD_PARTY_NOTICES.md`, `FAB_UNREAL_LICENSE_DECISION_2026-11-28.md`, `ASSET_PROVENANCE_AUDIT.md`. `PRIORITY_LICENCE_RESOLUTION_2026-11-29.md` is resolved for free noncommercial distribution (owner decision of 1 Dec 2026): no longer read it each session.
- Decision records resolve the questions they cover but do not prove implementation. Historical notes are not proof. If approved sources conflict, quote the exact passages and dates; ask the owner unless a newer approved decision resolves it.

## 2. Resume from verified state

1. Inspect the workspace: branch, HEAD, `git status`, local changes, Unreal version. Never discard or overwrite work you do not understand.
2. Fetch the remote. Verify `main`, the task branch, open PRs, relevant CI runs, and that `jeu-unreal` equals `main`.
3. Grep `SUIVI_PHASES_RIXE.md` for the current phase and blockers.
4. Report the handoff in a few lines: phase, last tested code commit, changes since, blockers, next verifiable action.

If files, Unreal or tools are unavailable, state what could not be inspected. Never claim unperformed verification.

## 3. Scope and investigation

- Work only within the owner's approved scope. Research or recommendations are not permission to implement. No change to scope, features, priorities, phases or deliverables without approval.
- Before proposing a feature, grep the spec and decision records for existing, overlapping, rejected or deferred ideas (compare user outcome and system responsibility, not wording). Disclose unavailable history.
- Inspect the real implementation and extend the existing owner system; never build a parallel one.
- Before acting, state goal, acceptance criteria, files to touch and material risks. Ask only if ambiguity could change approved behaviour or scope. No exploration or edit that does not serve an acceptance criterion.

## 4. Git and merging

- `main` is canonical. Task work uses a dedicated branch and PR. `jeu-unreal` is an automatic mirror (`sync-mirror.yml`), never a development branch. Never force-push, rewrite shared history, or reset/clean unknown work.
- Owner decision (2 Dec 2026): Claude Code may merge its own PRs (squash) when ALL hold: the required check "Static checks and asset-generator smoke tests" is green and the branch is up to date with `main`; for PRs touching `Source/`, `Content/` or `Config/`, a local UE build plus `CompileAllBlueprints` (and multi-client tests for network changes) are recorded in the PR body; the PR stays within approved scope; it does not touch `CLAUDE.md`, `.claude/**`, `LICENSE*`, `LICENCE_*`, `THIRD_PARTY_NOTICES.md`, `ASSET_PROVENANCE_*`, decision records, `.github/rulesets/**` or `.github/workflows/**` (those PRs stay open for the owner).
- Review the full diff and changed-file list before merging. After merging, verify the merge commit, CI on `main`, and equal `main` / `jeu-unreal` SHAs. If anything fails or is unclear, leave the PR open and report.

## 5. Engineering and evidence

- Smallest coherent change that meets the approved acceptance criteria. Tests chosen by risk; for networked changes use multiple clients on separate machines/networks where relevant. Local PIE alone does not prove Internet readiness.
- Record exact code commit, environment, procedure, results, logs, regressions and limits. Mark unrun checks **not run / not verified** with the reason. Assumptions, documentation changes, static CI or editor-only tests are never proof of a packaged build or a working online game.
- Follow spec section 24 for build and delivery. Never claim a build or link exists unless the artifact was produced and the exact link verified.

## 6. Safety, rights and authorization

Follow spec sections 11, 13-15 and 25, `LICENCE_DISTRIBUTION.md` and `THIRD_PARTY_NOTICES.md`.

- Budget is EUR 0. No spending, public release/distribution, sale, destructive or irreversible operation, data deletion or licence change without explicit owner approval.
- PolyForm Noncommercial applies only to rights-cleared original RIXE software; CC BY-NC 4.0 only to rights-cleared original RIXE artwork and documentation. Never apply either to Unreal Engine, Epic Examples/Starter Content, Fab/Learn/Quixel assets, plugins or third-party dependencies. Never claim Epic approved PolyForm. Verify template provenance, asset licences, plugin terms and packaged-build requirements before release.
- Fab: free listings only (Fab Standard or CC BY); never buy or sell. Raw Standard source files stay in the Git-ignored `FabPrivate/` and `Content/FabPrivate/`. Only CC BY items may enter the public repo, with credit in `THIRD_PARTY_NOTICES.md`. Follow `FAB_UNREAL_LICENSE_DECISION_2026-11-28.md` and `ASSET_PROVENANCE_AUDIT.md`.
- Player parity (owner decision, 29 Nov 2026): every player of the official build gets the same game and content; Fab assets are embedded in the packaged build. Never make a free Fab asset optional, platform-specific or player-specific. Only source-clone developers download Fab Standard assets into `FabPrivate/`.
- Cosmetic parity: same official catalogue, access rules and price for all players; no platform- or region-exclusive skins; no paid gameplay advantage. Paid cosmetic skins are purely visual and allowed only per `DECISIONS_SETTINGS_LICENSE_2026-11-28.md` section 6; nothing is on sale, and any sale needs explicit owner approval and the steps of `COMMERCIAL_COSMETICS_PLAN_2026-12-01.md`. Their source files stay in the Git-ignored `PaidPrivate/` and `Content/PaidPrivate/` or a private repo; never commit them.
- Do not merge external contributions into an official or commercial release until a signed contributor agreement has been reviewed and grants the owner the required commercial rights. A pull request is not an assignment.
- Unreal MCP is a local editor control surface, not a network service: shared auto-start disabled, listener on loopback, no untrusted origins, port never exposed.
- Protect credentials and private data; back up before risky operations and verify recovery. Stop if impact or rollback is unclear.

Autonomy applies only inside the approved scope.

## 7. Language and token economy

- English for communication, code, identifiers, comments, GitHub content, commits and new technical docs, unless the owner asks otherwise. Do not translate existing French documents wholesale.
- Search before reading; read line ranges; never re-read a file already seen; targeted diffs, not rewrites; concise reports. Never reduce reasoning depth, validation or safety to save tokens.
- Models: Opus for planning, architecture and hard debugging; Sonnet for executing a clear plan.
- Sub-agents are off by default: only for isolated, voluminous tasks, with Sonnet/Haiku and a short self-contained brief. For read-only digests of big logs, CSV profiles or `SUIVI_PHASES_RIXE.md`, use the `log-scout` agent (Haiku, `.claude/agents/`). Exception (owner request, 2 Dec 2026): the `rixe-director` skill runs the agent team (`rixe-spec-builder`, `rixe-security-auditor`, `rixe-cheat-hunter`, `rixe-release-manager`) when the owner asks for it.
- PRs follow `.github/pull_request_template.md` (evidence checklist).
- MCP and skills: unreal-mcp, computer-use, browser and GitHub MCP are off by default (use the `gh` CLI). Enable one only for a task that needs it, for that session.
- Sessions: one task per session. At about 100K context, write the handoff in `SUIVI_PHASES_RIXE.md` and ask the owner to `/clear`. After two attempts without progress, stop and report.

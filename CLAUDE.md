# RIXE — Claude Code Instructions

This file defines the agent workflow, not the product specification. Keep product requirements in their authoritative documents.

## 1. Source of truth

- `spec/INDEX.md` and the ordered section files in `spec/`: authoritative approved features, decisions, exclusions, dependencies, priorities, roadmap and acceptance criteria.
- `CAHIER_DES_CHARGES_RIXE.md`: generated aggregate mirror of `spec/`; do not edit it directly.
- `UNREAL.md`: implementation and technical state actually observed in Unreal.
- `DECISIONS_GAMEPLAY_2026-11-25.md`: approved gameplay decisions and provisional tuning values; read it whenever combat, scoring, sprint, ADS or respawn behaviour is involved.
- `DECISIONS_SETTINGS_LICENSE_2026-11-28.md`: owner-approved settings and licensing decisions, including FOV, graphics presets, intended health policy, official content/cosmetic parity (amended on 1 Dec 2026 to allow paid cosmetic skins under conditions) and licence scope; read it whenever these topics are involved. It records decisions, not proof of implementation.
- `COMMERCIAL_COSMETICS_PLAN_2026-12-01.md`: plan and repository rules for future paid cosmetic skins; read it whenever monetisation, cosmetics or commercial distribution is involved.
- `SUIVI_PHASES_RIXE.md`: verified progress, evidence, blockers and repository audit.
- `LICENSE`, `LICENSE-ARTWORK.md`, `LICENCE_DISTRIBUTION.md`, `THIRD_PARTY_NOTICES.md` and `FAB_UNREAL_LICENSE_DECISION_2026-11-28.md`: authoritative licence texts, Fab/Unreal publishing policy, scope, asset provenance and release blockers.
- `PRIORITY_LICENCE_RESOLUTION_2026-11-29.md`: top-priority open task (resolve the Epic/Unreal provenance exposure); read it at the start of every session and work on it first until its steps are done.
- This file: session workflow, change control, safety and working conventions.

The gameplay decision record supplements the specification for approved rules and provisional tuning; it does not prove implementation. Historical notes are not proof of current implementation. If approved sources conflict, identify the exact passages and dates; ask the owner unless a clear, approved newer decision resolves the conflict.

## 2. Resume from verified state

At each new session:

1. Inspect the actual workspace: repository, branch, HEAD, `git status`, untracked/local changes, available tools and Unreal version. Never discard or overwrite work you do not understand.
2. Fetch current remote state. Verify `main`, the task branch, open PRs, relevant CI runs and whether `jeu-unreal` matches `main`.
3. Read this file and `SUIVI_PHASES_RIXE.md`. Consult `UNREAL.md`, `DECISIONS_GAMEPLAY_2026-11-25.md`, `DECISIONS_SETTINGS_LICENSE_2026-11-28.md` and the licence register whenever relevant. The approved decision records resolve the questions they explicitly cover; do not ask the owner to decide them again unless a genuine conflict or new scope question exists. They do not prove that the corresponding Unreal settings or gameplay have been implemented.
4. Search `spec/INDEX.md` for the task; read the complete relevant section files in `spec/`, their dependencies and acceptance criteria. These files are authoritative. Do not edit the generated `CAHIER_DES_CHARGES_RIXE.md` mirror directly. After editing spec files, run `python Tools/split_spec.py join` and `python Tools/split_spec.py check` before committing.
5. Briefly report the verified handoff: phase, last code commit actually tested, changes since that evidence, blockers and next verifiable action.

If local files, Unreal or required tools are unavailable, state what could not be inspected or tested. Never claim unperformed verification.

## 3. Scope and investigation

- Work only within the owner's approved scope. Research or recommendations are not permission to implement. Do not change product scope, features, priorities, phases or deliverables without approval.
- Before proposing a new feature, search the entire current specification and all available decision records, prior proposals and conversation history for existing, overlapping, rejected or deferred ideas. Compare user outcome and system responsibility, not just wording. Disclose unavailable history; do not claim exhaustive novelty.
- Inspect the real implementation and existing owner system before planning. Extend that system rather than creating a parallel one.
- Give a concise plan with scope, relevant requirements, files and material risks. Ask if ambiguity could change approved behaviour or scope.

## 4. Git workflow

Follow the repository and branch rules in the specification: `main` is the canonical reference, task work uses a dedicated branch and PR, and `jeu-unreal` is a mirror rather than a development branch. Never force-push, rewrite shared history or reset/clean unknown work.

Review the complete diff and changed-file list. Merge only approved changes after required checks succeed. After merging, verify the merge commit, CI and equality of the `main` / `jeu-unreal` SHAs. Never assume synchronization succeeded.

## 5. Engineering and evidence

Implement the smallest coherent change that meets the approved acceptance criteria. Select tests according to risk and affected systems; for networked changes, use multiple clients and separate machines/networks where relevant. Local PIE alone does not prove Internet readiness.

Record the exact code commit, environment, procedure, results, logs/artifacts, regressions and limitations. Mark unrun checks **not run / not verified** with the reason. Never treat assumptions, documentation changes, static CI or editor-only tests as proof of a packaged build or working online game.

Follow section 24 of the specification for build and delivery requirements. Never claim a build or link exists unless the artifact was actually produced and the exact link verified.

## 6. Safety, rights and authorization

Follow the autonomy, budget, security and licensing rules in specification sections 11 and 13–15, 25, plus `LICENCE_DISTRIBUTION.md` and `THIRD_PARTY_NOTICES.md`.

- The approved budget is €0. No spending, public release/distribution, destructive or irreversible operation, data deletion or licence change without explicit owner approval.
- PolyForm Noncommercial applies only to rights-cleared original RIXE software; CC BY-NC 4.0 applies only to rights-cleared original RIXE artwork and documentation. Never apply either RIXE licence to Unreal Engine, Epic Examples/Starter Content, Fab/Learn/Quixel assets, plugins, or third-party dependencies.
- Never claim Epic has approved PolyForm. Verify template provenance, asset licences, plugin terms, and packaged-build requirements before release.
- The owner only wants free models from Fab: no paid asset purchases and no sales on Fab. Use only free listings explicitly under Fab Standard or CC BY. Keep raw Standard source files in the Git-ignored local folders FabPrivate/ and Content/FabPrivate/; add attribution and licence metadata for CC BY. Do not apply RIXE licences to third-party assets. Follow `FAB_UNREAL_LICENSE_DECISION_2026-11-28.md` and `ASSET_PROVENANCE_AUDIT.md`.
- Do not merge external contributions into an official or commercial release until a separate signed contributor agreement has been reviewed and grants the owner the required commercial rights. A pull request is not an assignment.
- Player parity with free Fab assets (owner decision, 29 Nov 2026): every player who installs the official build gets exactly the same game and content, because Fab Standard and CC BY assets are embedded in the packaged build, which the Fab licence allows to be distributed. Only developers who clone the source repository must download the Fab Standard assets themselves into the ignored `FabPrivate/` folders; this affects source builds, never the official build. Never make a free Fab asset optional, platform-specific or player-specific, and never add one to the public repository unless it is CC BY with credit in `THIRD_PARTY_NOTICES.md`. The owner will only take free items from Fab, never buy or sell there.
- The official game must preserve content/cosmetic parity: same official catalogue and access rules for all players; no platform-exclusive or region-exclusive skins and no paid gameplay advantage. Paid cosmetic skins are allowed only as set out in `DECISIONS_SETTINGS_LICENSE_2026-11-28.md` section 6 (owner decision of 1 Dec 2026): purely visual, same catalogue and same price for everyone. Nothing is on sale, and any sale still needs explicit owner approval and the steps in `COMMERCIAL_COSMETICS_PLAN_2026-12-01.md`. Local graphics presets may adapt rendering only.
- Source files of paid skins stay out of the public repository: keep them in the Git-ignored `PaidPrivate/` and `Content/PaidPrivate/` folders or a private repository, and never commit them.
- Treat the Unreal MCP server as a local editor control surface, not a network service: keep shared auto-start disabled, keep the listener on loopback, and do not add untrusted origins or expose its port remotely.
- Protect credentials and private data; back up affected data before risky operations and verify recovery. Stop if impact or rollback is unclear.

Autonomy applies only inside the approved scope.

## 7. English and context discipline

Use English for RIXE communication, code, identifiers, comments, GitHub content, commits and new or modified technical documentation unless the owner requests otherwise. Do not translate existing French documents wholesale. Prefer official English technical references.

Use the smallest context sufficient for reliable work: search first, then read complete relevant sections and dependencies. Expand to repository-wide inspection for cross-cutting, security-critical, completeness or novelty audits. Keep reports concise, never reasoning, validation or safety superficial to save tokens.

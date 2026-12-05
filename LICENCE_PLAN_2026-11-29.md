# RIXE: fastest path to a clean licence position (29 November 2026)

Not legal advice. This records the practical plan; it grants no licence and does not replace `LICENCE_DISTRIBUTION.md`, `THIRD_PARTY_NOTICES.md` or `FAB_UNREAL_LICENSE_DECISION_2026-11-28.md`.

## Update, 1 December 2026

- The provenance step below is done. The 539 Unreal packages were compared with a pristine First Person / Arena Shooter project and classified; the owner then decided how the remaining 206 packages are licensed (`SUIVI_PHASES_RIXE.md` sections 25 and 35). The manifest now covers 547 packages (`ASSET_PROVENANCE_AUDIT.md`).
- A free noncommercial test build, `v0.1.0-test.1`, is published. This does not authorise any commercial use.
- Commercial distribution stays blocked until a qualified legal review. Owner decision of 2 Dec 2026: nothing is paid in the game, so the paid cosmetic skins plan (`COMMERCIAL_COSMETICS_PLAN_2026-12-01.md`, added 1 Dec) was removed (commit `803c1c0`); that file no longer exists.
- The history of the repository still contains every file ever pushed. Only a private repository or an approved history rewrite changes that.

## What is already settled

- The code licence is no longer GPL (incompatible with Unreal EULA §6(c)). RIXE original code is PolyForm Noncommercial 1.0.0; original artwork/docs are CC BY-NC 4.0.
- No Fab asset is currently in the repository (`THIRD_PARTY_NOTICES.md`).

## What was still open on 29 November (historical; resolved by the update above)

The public repository tracked 539 Unreal packages. The manifest classified 251 as Epic template candidates (about 153 MB) and 213 as map external actors. Their provenance was not yet proven.

Under the Unreal EULA, "Examples" are the content in the engine's `Samples` and `Templates` folders, and the EULA allows distributing Examples (including modified) in source form. This is why template files can stay public, **but only if each file is proven to come from Templates**. "Starter Content" and Fab/Marketplace assets do not get that permission.

## Plan (historical: steps 1 and 2 were carried out on 1 December 2026)

1. **Prove provenance (owner, about 15 minutes, on a PC with UE 5.8).**
   Create a fresh project from the First Person template with the Arena Shooter variant, then run:
   `python Tools/audit_template_provenance.py --reference-content <fresh project>/Content`
   Files whose hash matches the fresh project are proven Examples and may stay public.
2. **Take every non-matching or non-template file out of the public tree** (move it to a private repository or `Content/FabPrivate/`, which is Git-ignored). Matching files stay.
3. **Fab assets: never in the public repository.** Fab Standard allows shipping them inside the game but not redistributing the raw files. Keep them in `FabPrivate/`, `Content/FabPrivate/` or a private repository. CC BY assets may be tracked with credits in `THIRD_PARTY_NOTICES.md`.
4. **Distribute the packaged (cooked) Windows build, not the source of third-party content.** Everyone downloads the same build, so content parity holds. Do not publish the build until step 1 and 2 are done.
5. **Longer term**, replace template and Fab content with original or CC BY assets so the repository no longer depends on any exception.

## Remaining limits

- Git history still contains every file ever pushed. Removing a file from `main` does not remove it from history; only a history rewrite or a private repository does that, and `CLAUDE.md` requires owner approval for a rewrite.
- The comparison script needs Unreal Engine installed; it cannot run in CI.

# RIXE — priority task: resolve the Epic/Unreal licence exposure (29 November 2026)

Status: **resolved for free noncommercial distribution by owner decision of 1 Dec 2026 (see Progress); commercial use still needs legal review.** Previously top priority. Owner decision of 29 Nov 2026: the official game is free, every player gets the same game and content, and Fab is used only for free Standard or CC BY items (never buy or sell). The owner granted blanket approval to apply the steps below without asking again, except where marked "confirm".

## Why

All 539 packages in `Content/` are `BLOCKED_PENDING_VERIFICATION` in `ASSET_PROVENANCE_MANIFEST.json`: 251 resemble the Epic First Person / Arena Shooter template, 213 are map external actors, 75 are `Content/Rixe`. They are publicly downloadable. Epic's EULA lets us redistribute only "Examples" (Samples and Templates folders of the install), and only when provenance is proven. This is not legal advice.

## Steps (in order)

1. Create a clean UE 5.8 project from the same First Person / Arena Shooter template. Run `python Tools/audit_template_provenance.py` against it as described in `ASSET_PROVENANCE_AUDIT.md`. Record which files are byte-identical.
2. Identical files: mark as Epic Examples in the manifest and `THIRD_PARTY_NOTICES.md` (they stay under Epic's EULA, never under RIXE licences).
3. Non-identical or unproven template-like files and external actors: inspect in the editor; replace with owner-made content or free Fab CC BY / Standard items, or remove them from tracking.
4. The 75 `Content/Rixe` files: verify authorship and dependencies. Anything depending on unproven Epic or third-party content stays blocked.
5. Add a bootstrap script or documented procedure so a source clone recreates template content from a legitimate local UE install and downloads Standard Fab items into `FabPrivate/` itself.
   - Status (1 Dec 2026): `Tools/bootstrap_template_content.py` now mirrors the exact UE 5.8 wizard layout (TP_FirstPersonBP + Arena Shooter packs). Run against the local `D:/UE_5.8` install: 0 missing, 333 identical, 123 different (left untouched). `--apply` verified on a fresh clone of `main` (`8a9843f`, 2 Dec 2026): with the clone untouched it copies nothing (the 333 identical files are still tracked, by design of step 2) and only creates the ignored `FabPrivate/` folders; after the 333 identical files were deleted from the clone's working tree, it restored all 333 byte-identical, left the 123 different files untouched, and `git status` stayed clean. Headless check of a fresh clone of `main` `557f4b7` (2 Dec 2026, after bootstrap): `Build.bat fpsEditor` Succeeded and `UnrealEditor-Cmd -run=CompileAllBlueprints` loaded and compiled 366 Blueprints (72 under `/Game`) with 0 errors, 0 warnings and 0 load failures; `git status` stayed clean. Since 2 Dec 2026, `--apply` prints a warning listing any copied file that is neither tracked nor Git-ignored, so it is not committed by mistake (checked with a probe file). Fab Standard items are still downloaded manually.
6. Update the manifest, `THIRD_PARTY_NOTICES.md`, `LICENCE_DISTRIBUTION.md` and `SUIVI_PHASES_RIXE.md`; run `python Tools/validate_project.py`. Use a branch and PR.
7. Packaged build parity: the official build embeds the Fab assets, so all players get identical content.

## Progress (1 December 2026)

- Step 1 **done**: reference reassembled from the local UE 5.8 install (no editor needed: the wizard copies template packages verbatim). Results: 333 exact, 123 same path/different bytes, 83 no match. Reproduce with `python Tools/bootstrap_template_content.py --ue-root <UE> --assemble-reference <DIR>` then `python Tools/audit_template_provenance.py --reference-content <DIR>/Content`.
- Step 2 **done**: the 333 exact files are `EPIC_EXAMPLE_VERIFIED_EXACT` in the manifest (Unreal EULA only), enforced by `Tools/validate_project.py`; `THIRD_PARTY_NOTICES.md` section 4 updated.
- Step 3 **partly done**: the 123 modified Examples and 8 added map packages reference only `/Engine/`, Epic template paths and `/Game/Rixe/` (import-table scan). They stay blocked until the owner/legal review accepts redistribution of modified Examples (EULA section 5(b) permits modified Examples, but this is not legal advice).
- Step 4 **partly done**: `Content/Rixe` (75) was added only by the owner account and Claude Code sessions and depends only on Engine/Epic template/RIXE content. Assigning a RIXE licence is a licence change and needs explicit owner approval.
- Steps 3-4 **done by owner decision (1 Dec 2026)**: the 123 modified Examples and 8 added map packages are redistributed as modified Examples under the Unreal EULA only; the 75 `Content/Rixe` files are original RIXE assets (30 PolyForm Noncommercial, 45 CC BY-NC 4.0). No file is blocked any more. The owner accepted proceeding without a paid legal review (EUR 0 budget).
- Step 6 **done** in the same PR (manifest, notices, distribution register, validator).
- Step 7: see `SUIVI_PHASES_RIXE.md` for the first public test build and its staged-content check.
- Still open, outside this task: commercial use (needs legal review), contributor agreement, and the Git-history exposure questions under "Confirm with the owner first".

## Confirm with the owner first

- Making the repository private meanwhile (GitHub settings; reversible).
- Removing files from Git **history** (rewrites shared history; make a full backup first). Removing them from the current tree is covered by the approval above.

## Evidence rule

Never claim the issue is solved until the audit script results are recorded and a legal review of the remaining items, if any, has been done.

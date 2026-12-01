# RIXE — priority task: resolve the Epic/Unreal licence exposure (29 November 2026)

Status: **top priority for the next desktop session with the Unreal editor.** Owner decision of 29 Nov 2026: the official game is free, every player gets the same game and content, and Fab is used only for free Standard or CC BY items (never buy or sell). The owner granted blanket approval to apply the steps below without asking again, except where marked "confirm".

## Why

All 539 packages in `Content/` are `BLOCKED_PENDING_VERIFICATION` in `ASSET_PROVENANCE_MANIFEST.json`: 251 resemble the Epic First Person / Arena Shooter template, 213 are map external actors, 75 are `Content/Rixe`. They are publicly downloadable. Epic's EULA lets us redistribute only "Examples" (Samples and Templates folders of the install), and only when provenance is proven. This is not legal advice.

## Steps (in order)

1. Create a clean UE 5.8 project from the same First Person / Arena Shooter template. Run `python Tools/audit_template_provenance.py` against it as described in `ASSET_PROVENANCE_AUDIT.md`. Record which files are byte-identical.
2. Identical files: mark as Epic Examples in the manifest and `THIRD_PARTY_NOTICES.md` (they stay under Epic's EULA, never under RIXE licences).
3. Non-identical or unproven template-like files and external actors: inspect in the editor; replace with owner-made content or free Fab CC BY / Standard items, or remove them from tracking.
4. The 75 `Content/Rixe` files: verify authorship and dependencies. Anything depending on unproven Epic or third-party content stays blocked.
5. Add a bootstrap script or documented procedure so a source clone recreates template content from a legitimate local UE install and downloads Standard Fab items into `FabPrivate/` itself.
   - Status (1 Dec 2026): `Tools/bootstrap_template_content.py` added (dry run by default; copies only missing files, never overwrites). Not yet run against a real UE 5.8 install: **not verified**. Fab Standard items are still downloaded manually.
6. Update the manifest, `THIRD_PARTY_NOTICES.md`, `LICENCE_DISTRIBUTION.md` and `SUIVI_PHASES_RIXE.md`; run `python Tools/validate_project.py`. Use a branch and PR.
7. Packaged build parity: the official build embeds the Fab assets, so all players get identical content.

## Confirm with the owner first

- Making the repository private meanwhile (GitHub settings; reversible).
- Removing files from Git **history** (rewrites shared history; make a full backup first). Removing them from the current tree is covered by the approval above.

## Evidence rule

Never claim the issue is solved until the audit script results are recorded and a legal review of the remaining items, if any, has been done.

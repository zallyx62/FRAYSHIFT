# RIXE — Fab and Unreal licensing decision
**Reviewed:** 28 November 2026  
**Status:** operational repository policy. This document does not replace the contracts accepted with Epic or qualified legal advice.

## Decision in one page

RIXE keeps its approved source-available licensing split:

- Original RIXE software: PolyForm Noncommercial 1.0.0, limited to rights-cleared software listed in \`THIRD_PARTY_NOTICES.md\`.
- Original RIXE artwork and written documentation: CC BY-NC 4.0, limited to rights-cleared works listed in \`THIRD_PARTY_NOTICES.md\`.
- Unreal Engine, Epic Examples/Starter Content, Fab/Learn/Quixel material, plugins and other third-party works: their own terms only.

**Do not submit current RIXE repository files covered by PolyForm Noncommercial or CC BY-NC 4.0 to Fab. Do not submit any of the 539 currently unverified Unreal packages, Epic/template material, third-party material, or derivatives of those works.**

For future Fab publishing, use a separate Fab-only asset line: new, independently authored resources; no reuse or derivation from RIXE assets already published under non-commercial terms, Unreal Examples/Starter Content, Fab/Learn/Quixel assets, plugins, or other third-party material; complete ownership/provenance evidence; no PolyForm or CC BY-NC grant on that Fab-only package; and submission under the current Fab publisher agreement and Fab Standard License. Keep this production line outside the public RIXE repository. This avoids relying on an uncertain dual-licensing interpretation.

This is a practical route to Fab, not a declaration that Epic has approved the RIXE licences or that the current Fab publisher agreement has been legally reviewed.

## 1. Do not confuse the three agreements

### A. Unreal Engine EULA

The current Unreal Engine EULA expressly separates the engine's "Licensed Technology" (Engine Code, Examples and Starter Content) from separate "Content". Assets acquired through an Epic-operated marketplace, including Fab, are expressly outside the Licensed Technology definition and are governed by their own applicable content licence. See [Unreal Engine EULA §1](https://www.unrealengine.com/eula/unreal).

Section 6(c) prohibits combining, distributing or otherwise using Licensed Technology with material under a licence that would require all or part of the Epic Licensed Technology to be governed by different terms. Its examples are GPL, LGPL (subject to the stated dynamic-linking exception) and CC BY-SA. PolyForm Noncommercial and CC BY-NC 4.0 are not named. That omission is **not** express approval; equally, the text does not say that every non-commercial licence automatically makes an Unreal project incompatible. Keep the licence scopes separate and do not apply a RIXE licence to Epic technology.

Section 4 requires Licensed Technology in a distributed Product to be in object code and inseparable from that Product. Section 5(b) separately allows redistribution of actual Unreal "Examples", including modifications, in source or object code. The Examples permission applies only after the actual files are proved to come from the installation's Samples or Templates folders. The name of a starter template or a directory path is not sufficient evidence.

### B. Fab buyer licence

Fab publishes a Standard License for buyers. Epic's public summary says the buyer may use Standard-licensed assets commercially, modify and integrate them into a project, distribute the project commercially with the asset incorporated, and share the asset with collaborators working on that project. The buyer may not resell or freely redistribute the asset on a standalone basis. The summary itself says it is not legally binding; the full Fab EULA controls. See [Fab EULA](https://www.fab.com/eula) and [Fab licences and pricing](https://dev.epicgames.com/documentation/en-us/fab/licenses-and-pricing-in-fab).

The Personal and Professional tiers concern the **buyer's** gross commercial revenue over the previous 12 months. They are not Unreal Engine royalties, Unreal seat fees, or a seller's revenue-share rate. The public documentation describes the threshold around USD 100,000; consult the full Fab EULA for the exact treatment at the boundary.

If a product was migrated from the old Unreal Engine Marketplace, its listing may still identify the legacy UE Marketplace License in the Details panel. Epic says that legacy licence continues to apply to that product until the publisher updates it, and that new products cannot be published under the legacy licence. Never assume that a migrated product has switched to Standard merely because it now appears on Fab. See [Purchasing and downloading assets in Fab](https://dev.epicgames.com/documentation/en-us/fab/purchasing-and-downloading-assets-in-fab).

**RIXE use rule:** a Fab asset with a valid Standard licence can be used in RIXE commercially within that licence, including in an integrated game build. Do not put its raw source files in this public repository or redistribute them as a standalone asset; keep them in the permitted project/collaborator workflow. Record the listing, exact licence shown, acquisition date and dependencies. For legacy Marketplace or Quixel acquisitions, retain the exact historical licence.

### C. Fab publisher agreement

Publishing is governed by a separate **Fab Distribution Agreement**. Epic's [Fab legal documents page](https://www.fab.com/legal) lists the Distribution Agreement (publisher rights and obligations) separately from the Fab EULA (buyer-to-publisher asset use agreement). Epic's [publisher onboarding guide](https://dev.epicgames.com/documentation/en-us/fab/publisher-get-started-in-fab) says the seller must accept the Distribution Agreement during account setup, before setting up the publisher profile.

The current Fab Distribution Agreement is served through the seller/onboarding page and its complete text was not available in the public page extraction used for this review. A separate, publicly accessible **legacy UE Marketplace Distribution Agreement** still contains a "Prohibited License" definition that includes certain non-commercial-only and source-disclosure terms and prohibits submissions containing material under such licences or derivatives. See [legacy Marketplace Distribution Agreement](https://www.unrealengine.com/marketplace-distribution-agreement), particularly sections 2(c) and 11. Epic's current Fab documentation separately confirms that the old UE Marketplace **buyer** licence is being phased out for migrated products; it does not, by itself, prove that every clause of the legacy seller agreement has or has not been carried into the current Fab Distribution Agreement.

Therefore, do not claim that the current Fab publisher agreement expressly approves PolyForm or CC BY-NC, and do not assume the legacy seller clause is identical to the current Fab agreement. The RIXE rule is deliberately conservative: existing RIXE works already distributed under non-commercial terms are excluded from Fab submissions unless the actual current seller agreement and the exact asset are reviewed and cleared. The separate Fab-only asset line above avoids putting a non-commercial licence on the submitted material in the first place.

## 2. What may be submitted to Fab

A future RIXE Fab product must pass every item below before submission:

1. It is a new, independently created asset or pack, kept outside the public RIXE repository and not placed under PolyForm Noncommercial or CC BY-NC 4.0.
2. Its author and every contributor are identified. Written agreements cover the commercial rights that the publisher must grant. A GitHub pull request or informal permission is not a copyright assignment.
3. No element is copied from, extracted from, modified from, or derived from current RIXE non-commercial assets, Unreal Examples/Starter Content, Fab/Learn/Quixel downloads, plugins, games, or other third-party material.
4. Every mesh, texture, animation, sound, font, reference image, tool dependency and included file has a source, version, rights holder and licence record. Trademarks, logos, character likenesses and third-party designs are excluded unless separately authorised.
5. The submitted package contains only the asset files and supporting material needed for the listing. Do not include Engine Code, Editor/Developer tools, Epic example content, unlicensed plugins, or unrelated project content.
6. Read and accept the current Fab Distribution Agreement in the publisher account. Confirm that the actual terms and the intended Standard licence allow the exact product and delivery format. Retain the accepted agreement/version and submission evidence.
7. Submit the listing for Fab's review. Approval by the automated uploader or acceptance of a ZIP file is not proof of intellectual-property clearance.

If any item fails, do not submit that product. Do not attempt to solve a prohibited-licence issue simply by adding a second licence label to the same existing asset.

## 3. Unreal Engine fees for the RIXE game are a separate calculation

The current Unreal EULA separates seat subscriptions from royalties:

- Developers using Unreal only to develop games offered to the general public do not need seats for that use. For other uses, the EULA also has a personal/indie exception while the individual and its corporate group have generated less than USD 1,000,000 gross revenue in the previous 12 months.
- A revenue-generating Royalty Product does not incur royalties until its lifetime gross revenue exceeds USD 1,000,000. The EULA also excludes a calendar quarter in which that Product generates less than USD 10,000.
- The standard royalty rate is 5% of applicable Royalty Revenue. A qualifying "Launch Everywhere with Epic Release" can receive a 3.5% rate while it continues to meet the EULA's release and parity requirements.
- The EULA excludes revenue from sales of the Product on Fab Marketplace or Epic Games Store, and certain in-Product purchases using Epic payment services, from Royalty Revenue.

The $100,000 Fab buyer-tier threshold and the $1,000,000 Unreal seat/royalty thresholds measure different things and must never be conflated. See [current Unreal Engine EULA, sections 3–6 and Royalty Addendum](https://www.unrealengine.com/eula/unreal).

## 4. Repository status and immediate actions

- The current owner-approved PolyForm and CC BY-NC licence files remain unchanged.
- The public repository contains 539 Unreal \`.uasset\` / \`.umap\` packages. Their manifest status is still \`UNASSIGNED_PENDING_VERIFICATION\` / \`BLOCKED_PENDING_VERIFICATION\`. Path-based grouping is not proof of authorship, source, permission or redistribution rights.
- The status in the manifest is a tracking control, not an access-control mechanism. Those binaries remain present in the public Git history; this decision does not delete assets or rewrite history.
- No current RIXE binary package is cleared for Fab submission.
- Fab can be used as an asset source for RIXE under the exact buyer licence shown on each listing. Future seller products must follow the separate Fab-only pipeline above.
- The remaining legal release checks are the actual current Fab publisher agreement for any seller submission, proof of asset provenance, plugin/dependency licences, the packaged build's EULA/notices, and qualified review of the real combined project under Unreal EULA §6(c).

## Official sources checked on 28 November 2026

- [Fab legal documents](https://www.fab.com/legal)
- [Fab EULA / Standard License summary](https://www.fab.com/eula)
- [Fab licences and pricing](https://dev.epicgames.com/documentation/en-us/fab/licenses-and-pricing-in-fab)
- [Fab publisher onboarding](https://dev.epicgames.com/documentation/en-us/fab/publisher-get-started-in-fab)
- [Fab publishing workflow](https://dev.epicgames.com/documentation/en-us/fab/publishing-assets-for-sale-or-free-download-in-fab)
- [Fab migrated/legacy asset licences](https://dev.epicgames.com/documentation/en-us/fab/purchasing-and-downloading-assets-in-fab)
- [Unreal Engine EULA](https://www.unrealengine.com/eula/unreal)
- [Legacy UE Marketplace Distribution Agreement](https://www.unrealengine.com/marketplace-distribution-agreement)

This record is a technical and operational licensing policy, not a legal opinion. Epic's complete current Fab Distribution Agreement and the exact release artefact must be reviewed before a Fab seller submission or public/commercial release.
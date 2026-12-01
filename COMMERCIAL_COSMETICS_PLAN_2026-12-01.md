# FRAYSHIFT: paid cosmetic skins plan (1 December 2026)

**Status:** owner decision of 1 Dec 2026 (recorded in `DECISIONS_SETTINGS_LICENSE_2026-11-28.md` section 6). This is a plan only. Nothing is on sale, no payment system exists, and no commercial release is approved. Not legal advice.

## 1. Rule

Paid cosmetic skins may be sold in a future official release only if all of these hold:

- Visual only: no change to gameplay, hitboxes, information available to players, or competitive fairness.
- Same official catalogue, same price and same access rules for every player, on every platform and in every region (store tax differences aside).
- No paid gameplay advantage, no platform-exclusive or region-exclusive cosmetic.
- Free official content updates stay free for everyone; no higher-quality official model or effect is withheld behind payment.

Not decided: random paid packs (loot boxes), limited-time exclusives, a premium currency. Each needs its own owner decision and a check of the consumer-protection rules in the target regions.

## 2. When

Not now. Recommended gate before the first sale: a game worth coming back to (phase 6 quality and performance checks), an active community, and a qualified legal review (see section 6). This gate is a recommendation, not an approved phase change.

## 3. Repository rules

- Source files of paid skins (Blender files, textures, Unreal packages) stay out of the public repository: use the Git-ignored folders `PaidPrivate/` and `Content/PaidPrivate/`, or a separate private repository.
- Players receive paid skins only inside the cooked official build, never as raw files.
- The public repository keeps the PolyForm Noncommercial and CC BY-NC 4.0 licences for the content it contains. The owner, as rights holder of original work, can sell their own work; third parties cannot.
- Skins must be original work. Fab Standard and Marketplace assets must not be resold as the basis of a paid skin, and paid skins must not embed third-party content without a licence that allows it.
- Do not merge external contributions into a commercial release without the signed contributor agreement required by `CLAUDE.md` section 6.
- Keep the Blender source files and a dated record of the human authorship of each skin.

## 4. Epic and Unreal

Checked on 1 Dec 2026 against Epic's published terms; re-check at release time.

- A game that ships Unreal Engine code at runtime owes Epic a 5% royalty on lifetime gross revenue above USD 1 million per product. Revenue from the Epic Games Store is royalty-free.
- In-game purchases and microtransactions count as product revenue, so skin sales count towards that threshold.
- Epic asks developers to notify them with the Release Form in the Developer Portal before shipping a royalty-bearing product, and to file quarterly royalty reports once royalties are due.
- Sources: https://www.unrealengine.com/en-US/license and https://www.unrealengine.com/en-US/faq

## 5. Steam and payments

- Selling on Steam needs a separate commercial product and build, distinct from the free noncommercial test builds.
- Steam's onboarding fee, tax and identity forms, and payout rules must be checked when the time comes; they are not verified here.
- Epic Online Services terms apply to any EOS feature used by a commercial product; they are not verified here.

## 6. Open items before any sale

1. Qualified legal review of the concrete project: Unreal EULA (Examples, modified Examples), the licence position in `PRIORITY_LICENCE_RESOLUTION_2026-11-29.md` and `LICENCE_PLAN_2026-11-29.md`, and the commercial licence statement for the sold build.
2. Check Anthropic's terms for commercial use of outputs for any part of a skin produced with Claude, and note that copyright protection of AI-generated parts may be limited.
3. Fill in Epic's Release Form before the first revenue.
4. Owner decision on the undecided items in section 1.
5. Update the `spec/` sections that state the cosmetic parity rule, then run `python Tools/split_spec.py join` and `python Tools/split_spec.py check`. This change does not edit `spec/` or the generated `CAHIER_DES_CHARGES_RIXE.md`.

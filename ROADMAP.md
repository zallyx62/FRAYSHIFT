# FRAYSHIFT: roadmap at a glance

This is a reading aid, not a replacement. Nothing is removed from `spec/`, which stays the authoritative source for every approved idea, decision and acceptance criterion. Section 12 of the spec defines the mandatory phase order; `SUIVI_PHASES_RIXE.md` records which phases are actually validated and with what evidence. This page only summarises both. RIXE is the former code name (see `README.md`).

**Gate before any distribution:** the licence position (`PRIORITY_LICENCE_RESOLUTION_2026-11-29.md`, `LICENCE_PLAN_2026-11-29.md`). Prove template provenance for the 539 tracked Unreal packages, keep raw Fab Standard files out of the public tree, and publish no build before that is done.

| Phase | What it delivers | Status (per `SUIVI_PHASES_RIXE.md`) |
|---|---|---|
| 0 | Safeguards and verified baseline | Accepted by the owner, 24 Nov 2026 |
| 1 | First playable Windows loop: one pilot map, one simple mode, bots; local Development build | Accepted by the owner, 24 Nov 2026 (build not distributed) |
| 2 | Combat, server authority and network foundations on the pilot map | Not verified (work in progress) |
| 3 | EOS and private parties between friends; minimal community protection prepared | Not verified |
| 4 | Public matchmaking and lobbies (BO2-style main path); launch content, up to three maps | Not verified |
| 5 | Durable data, progression and community services | Not verified |
| 6 | Quality, performance and alpha preparation | Not verified |
| 7 | Complete PC version, formally validated | Not verified |
| 8 | Steam Deck compatibility, only after phase 7 is formally validated | Not verified |
| 9 | PlayStation ports, long term | Not verified |

Community protection (mute, block, simple reporting, anti-spam) is prepared in phase 3 and reinforced in phase 4, before any public opening. Everything else in `spec/` (ranked play, replays, community creation, crosshair, graphics presets, localisation, destruction, cosmetics, and so on) stays planned and is scheduled by its own dependencies, after these foundations.

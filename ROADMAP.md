# FRAYSHIFT — development roadmap

**Last checked: 5 December 2026.** This is a phase summary, not the functional specification. Approved features and acceptance criteria live in [spec/](spec/); the verified progress log records what has actually been tested.

FRAYSHIFT is a free team-based arena FPS. There is no paid content of any kind: no paid skins, cosmetics, DLC, packs, loot boxes, premium currency or paid gameplay advantages. All official content and updates are free.

The free, non-commercial Windows test build was published on 1 December 2026 as [v0.1.0-test.1](https://github.com/zouavi/FRAYSHIFT/releases/tag/v0.1.0-test.1). It is a playable prototype, not a finished game or alpha, and was built from commit `27b98e4`. It predates the current `main` branch.

## Mandatory development sequence

| Phase | Deliverable | Status as of 5 Dec 2026 |
|---|---|---|
| 0 | Repository safeguards and verified baseline | Accepted by the owner, 24 Nov 2026 |
| 1 | First playable Windows loop: one pilot map, one simple mode, bots; local Development build | Accepted by the owner, 24 Nov 2026 |
| 2 | Combat, server authority and network foundations on the pilot map | In progress; not formally validated |
| 3 | EOS identity, P2P, invites and private parties integrated; full validation remains | Implemented in source; phase not formally validated |
| 4 | Public matchmaking and lobbies (BO2-style main path); launch content, up to three maps | Internal prototype; not formally validated |
| 5 | Durable data, progression and community services | Not started |
| 6 | Quality, performance and alpha preparation | Not started |
| 7 | Complete PC version, formally validated | Not started |
| 8 | Steam Deck compatibility, after phase 7 is formally validated | Not started |
| 9 | PlayStation ports, long term | Not started |

**Only phases 0 and 1 are formally validated.** Phase 2 remains unvalidated. Phase 3's EOS identity, P2P transport, invitations and private-party systems are integrated in `main` and have passed controlled PC + virtual-machine tests, but phase 3 itself remains unvalidated: two separate physical PCs/networks and other acceptance criteria are still outstanding. Phase 4 is an internal prototype; it is not public matchmaking.

## Required order and gates

1. Complete and validate the PC foundations before moving on to later platform work.
2. Finish and validate combat authority and network foundations; the EOS private-party implementation is already integrated, but phase 3 must still pass its remaining acceptance tests.
3. Prepare basic community protection before any public opening.
4. Validate the public lobby and launch content before durable progression and alpha preparation.
5. Formally validate the complete PC version before starting the Steam Deck compatibility phase.
6. Treat PlayStation work as long-term and after the PC and Steam Deck milestones.

Community protection (mute, block, simple reporting and anti-spam) is prepared in phase 3 and reinforced in phase 4, before public matchmaking is opened.

Everything else in `spec/` remains scheduled according to its dependencies. The existence of an approved feature in the specification does not mean that it is already implemented or part of the current test build.

For verified test evidence, blockers and the next actions, see [SUIVI_PHASES_RIXE.md](SUIVI_PHASES_RIXE.md). For task workflow and the document map, see [DEVELOPMENT.md](DEVELOPMENT.md).

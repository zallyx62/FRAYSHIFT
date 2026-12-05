# FRAYSHIFT

[![Validation](https://github.com/zouavi/FRAYSHIFT/actions/workflows/validate.yml/badge.svg)](https://github.com/zouavi/FRAYSHIFT/actions/workflows/validate.yml)
![Unreal Engine 5.8](https://img.shields.io/badge/Unreal%20Engine-5.8-0e1128)
![Windows](https://img.shields.io/badge/Platform-Windows%20PC-0078d4)
![Free game](https://img.shields.io/badge/Game-Free-2ea44f)

**FRAYSHIFT is a free team-based arena FPS in development with Unreal Engine 5.8.** The first target is Windows PC. This repository contains the game project, development tools and project documentation.

FRAYSHIFT is free for every player: there are no paid skins, cosmetics, DLC, packs, premium currency or paid gameplay advantages.

> **English summary:** FRAYSHIFT is a free team-based arena FPS under development in Unreal Engine 5.8. Windows PC comes first. The current public download is an early, non-commercial test build, not a finished game or alpha. The project is source-available under non-commercial terms, not OSI-approved open source.

## Play the public test build

<https://github.com/zouavi/FRAYSHIFT/releases/tag/v0.1.0-test.1>

The currently published Windows x64 test build is **v0.1.0-test.1**, published on 1 December 2026. It was built from commit \`27b98e4\` in Development configuration. **It is older than the current \`main\` branch and does not include every feature that has since been developed in the repository.**

### Install and launch

1. Download \`FRAYSHIFT-test-27b98e4-win64.zip\` from the release and extract the whole folder.
2. Run \`fps.exe\`.
3. The game starts in the arena with bots. Press **M** to open the menu.
4. Windows SmartScreen may warn because the build is unsigned. Only proceed when the archive came from the official FRAYSHIFT release and its SHA-256 matches the value below.

SHA-256:

\`b1cf4fc8647120256c80cb8b0bb1fe14aa2f9531d51572a98d314ea4b985e897\`

### What is included in this build

- A playable arena with bots.
- Direct-IP multiplayer using a listen host and UDP port **7777**.
- The host selects **M → Héberger**; other players enter the host's IP address and select **Rejoindre**.
- Over the Internet, the host may need to forward UDP 7777 on their router. A virtual LAN can also be used.

**Not included:** Epic Online Services lobbies, invitations, EOS voice chat and public matchmaking. This download is a test prototype, not a finished game or an alpha.

### What has actually been tested

- The archive was extracted to a clean folder and launched without a crash.
- Host and client were tested on the same physical PC over loopback, including two match restarts.
- **Play between separate physical computers and play over the Internet have not been verified.**

For the exact test record and limitations, see the [published release notes](https://github.com/zouavi/FRAYSHIFT/releases/tag/v0.1.0-test.1) and [player notice](Tools/release/PLAYER_NOTICE.txt).

## Project status

**Status checked: 5 December 2026.** The table below describes the development project on \`main\`, not the older downloadable test build.

| Phase | Scope | Status |
|---|---|---|
| 0 | Repository safeguards and verified baseline | Validated |
| 1 | First playable Windows FPS loop | Validated |
| 2 | Combat, server authority and network foundations | In progress; not validated |
| 3 | EOS and private parties | In progress; not validated |
| 4 | Public matchmaking and launch content | Internal prototype; not validated |
| 5–9 | Persistent data, quality, complete PC version, Steam Deck and consoles | Not started |

No phase after phase 1 is formally validated. Read the [roadmap](ROADMAP.md) for the phase sequence and [verified progress log](SUIVI_PHASES_RIXE.md) for evidence, blockers and exact test coverage.

## Run the project from source

The development project requires:

- Unreal Engine **5.8**.
- Windows and Visual Studio with the C++ components required by Unreal Engine.
- A local clone of this repository.

Then open \`fps.uproject\` at the repository root in Unreal Editor. The project currently uses a **listen-server** model: one player hosts a session. A dedicated-server target has not been produced.

See [DEVELOPMENT.md](DEVELOPMENT.md) before changing the project. CI checks repository consistency and tools; a green CI result does not mean Unreal has compiled the project or that multiplayer has been tested over the Internet.

## Documentation

| Start here for… | Document |
|---|---|
| Development phases and their order | [ROADMAP.md](ROADMAP.md) |
| Verified implementation status, tests and blockers | [SUIVI_PHASES_RIXE.md](SUIVI_PHASES_RIXE.md) |
| Developer workflow and document map | [DEVELOPMENT.md](DEVELOPMENT.md) |
| Approved features and acceptance criteria | [spec/INDEX.md](spec/INDEX.md) |
| Technical state observed in Unreal | [UNREAL.md](UNREAL.md) |
| Reporting security issues | [SECURITY.md](SECURITY.md) |
| Contributing code or documentation | [CONTRIBUTING.md](CONTRIBUTING.md) |
| Licence scope and third-party notices | [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) |

Most detailed project documents are currently written in French. The short project overview above is also summarised in English.

## Repository layout

- \`Content/\` — Unreal maps, Blueprints and assets.
- \`Source/\` — C++ game module.
- \`Config/\` — shared Unreal project configuration.
- \`Tools/\` — validation, asset-generation and test scripts.
- \`spec/\` — authoritative feature specification and decisions.
- \`.github/\` — CI workflows, repository rules and issue/PR templates.
- \`.claude/\` and \`CLAUDE.md\` — Claude Code project instructions and agent workflows.

## Contributing and security

Bug reports and feature proposals should use the repository's issue templates. A proposal is not approval to change the project's scope or roadmap.

External contributions are not merged into an official release until the contributor's rights and the required written agreement have been reviewed. Read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request.

Do not publish credentials, exploitable vulnerabilities or private player data in public issues. Follow [SECURITY.md](SECURITY.md) for security reports.

## Licence

The project is **free to play**, but that does not make every repository file open source:

- Original RIXE/FRAYSHIFT software is covered by [PolyForm Noncommercial 1.0.0](LICENSE).
- Original artwork and documentation are covered by [CC BY-NC 4.0](LICENSE-ARTWORK.md).
- These are non-commercial, source-available terms, not OSI-approved open-source licences.
- Unreal Engine, Epic template Examples, Fab content, plugins and other third-party material remain under their own applicable terms. The FRAYSHIFT licences do not replace those terms.

See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), [ASSET_PROVENANCE_AUDIT.md](ASSET_PROVENANCE_AUDIT.md) and [LICENCE_DISTRIBUTION.md](LICENCE_DISTRIBUTION.md) for the documented scope and limitations. No qualified legal review has been obtained; these documents are not legal advice.

**Public name:** FRAYSHIFT. RIXE is the former internal code name and remains in some source paths and historical documents.

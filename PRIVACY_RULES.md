# RIXE / FRAYSHIFT — privacy rules (draft for owner review)

Status: **draft, 2 December 2026, updated 5 December 2026**. Phase 3 item 6 asks for privacy rules before any public test. This file describes what the game does today, based on the code. It is not legal advice. Before an official public release, the owner must review it and adapt it into a player-facing policy, for example in `Tools/release/PLAYER_NOTICE.txt`.

## 1. Data the game handles

| Data | Where it lives | Who can see it | Kept for |
|---|---|---|---|
| Display name (chosen in game, max 20 characters after server sanitising, `RixeName::MaxLength`) | Saved locally; sent to the host and shown to players in the same match | Players in the match | Locally until changed; not stored by the host after the match |
| EOS product user id (anonymous by default; created from a device id; no email or real name) | Created by Epic Online Services (EOS); replicated to the players in the same match so they can block or report a stable identity | Epic (as service provider); the game code of players in the same match (never shown in the UI) | As long as the EOS user exists (Epic's terms) |
| Optional Epic account (`/epic`; added 3 Dec 2026): Epic account id, display name, friends list, presence | Handled by EOS Auth, Friends, UserInfo and Presence. The Epic account is linked to the EOS product user id. A stored sign-in token is kept by the EOS SDK until `/epic off`. The preference is saved in `Saved/RixeEpic.txt` | Epic; the player's Epic friends see "RIXE : au menu" or "RIXE : en partie". While hosting, the private code is shared with Epic friends only if `/presence on` (default on, `/presence off` to stop) | Until the player signs out (`/epic off`) or removes the link in their Epic account |
| Text chat | In memory on the host and clients (last 8 lines) | Players in the match | Not saved to disk by the game; gone when the match ends |
| Voice chat | Streamed during the match only | Players in the match | **Never recorded** |
| Block list | `Saved/RixeSafety/Blocked.txt` on the player's own PC (display name plus EOS id when known) | Only that PC; never sent | Until the player unblocks, or deletes the file |
| Text-chat mute list | In memory | Only that PC | For the game session |
| Player reports (category, up to 200 characters of context, reporter and reported EOS ids) | Sent to EOS Player Reports | The project owner through the Epic Developer Portal | Epic's retention for the Reports service; to be confirmed by the owner before release |
| Game logs (`Saved/Logs`) | The player's PC | Only that PC, unless the player shares them | Rotated by Unreal Engine. EOS ids are written in shortened form only |

The game does not collect location, contacts, payment data or analytics. Unreal Engine crash reports are not sent automatically by RIXE builds; this must be re-checked for each packaged build.

## 2. Rules for developers (and for the agent)

1. **Minimise.** Add no new personal data without updating this file and asking the owner.
2. **Identity in logs.** Never log a full EOS product user id, IP address or credential. Use the shortened form (`URixeOnlineSubsystem::Redact`).
3. **Keep EOS ids out of the UI.** Never display an EOS product user id to players.
4. **Voice.** Never record voice. Never upload text chat for storage.
5. **Local tools.** Block and mute stay local and are never sent to anyone. Reports go only to EOS Player Reports.
6. **No automatic sanctions.** No automatic penalty from one report or from an opaque score (spec section 17.2).
7. **Secrets.** EOS credentials stay in Git-ignored files (`secrets.eos.json`, `Config/UserEngine.ini`). Never commit them.
8. **Report limits.** Reports are rate-limited on the client: one per target per 10 minutes, five per hour. The context is limited to 200 printable characters.

## 3. Owner decisions still needed before an official public release

- Name of the data controller and a contact address for privacy requests.
- How a player can ask for deletion of their EOS user and reports, and how long reports are kept.
- Wording of the player-facing notice (French and English).
- Whether a legal review is needed for the regions where the game is distributed.

# Security Policy

RIXE is under active development. No public release channel is currently declared as a supported production release.

## Reporting a vulnerability

- Do not publish an exploitable vulnerability, proof-of-concept exploit, credential, token, or private player data in a public issue or pull request.
- Prefer GitHub private vulnerability reporting for this repository when that feature is enabled.
- If private reporting is unavailable, contact the repository owner through the GitHub profile and request a private reporting route. Do not include secrets in the initial public message.
- Include the affected commit or build, the impacted component, reproduction steps, expected and observed behaviour, and a severity/impact summary. Redact personal data and authentication material.
- Do not test against other players' systems or services without permission.

## Scope and status

- Treat the default branch as the current source of truth and verify the exact commit before reporting.
- Reports about Unreal Engine, Epic content, or third-party plugins should identify the relevant upstream component and version.
- A green static CI run does not mean the packaged game or its network security has been fully tested.

# Security Policy

RIXE is under active development. No public release channel is currently declared as a supported production release.

## Reporting a vulnerability

- Do not publish an exploitable vulnerability, proof-of-concept exploit, credential, token, or private player data in a public issue or pull request.
- Prefer GitHub private vulnerability reporting for this repository when that feature is enabled.
- If private reporting is unavailable, contact the repository owner through the GitHub profile and request a private reporting route. Do not include secrets in the initial public message.
- Include the affected commit or build, the impacted component, reproduction steps, expected and observed behaviour, and a severity/impact summary. Redact personal data and authentication material.
- Do not test against other players' systems or services without permission.

## Local Unreal editor automation

- The optional Unreal MCP plugins are Editor tooling, not a public game service. The shared project default keeps automatic MCP server startup disabled; enable it only on a developer machine that needs the integration.
- The configured `ServerDefaultMap` and `GlobalDefaultServerGameMode` are future dedicated-server defaults only. They do not mean a dedicated-server executable exists; the current project still lacks the C++ Server target required by Epic's UE 5.8 workflow. Do not expose or operate an unbuilt server based on configuration alone. See [Epic's dedicated-server requirements](https://dev.epicgames.com/documentation/unreal-engine/setting-up-dedicated-servers-in-unreal-engine).
- Epic documents the Editor MCP listener as loopback-only by default and without an authentication layer. Keep it bound to `127.0.0.1` / localhost, do not expose its port to a LAN or the Internet, and do not add untrusted origins. Stop the server when it is not needed. See [Epic's Unreal MCP security guidance](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor).
- Keep per-user MCP preferences in the ignored `Saved/Config/<Platform>Editor/EditorPerProjectUserSettings.ini`; do not commit personal auto-start or listener settings to the shared project defaults.

## Scope and status

- Treat the default branch as the current source of truth and verify the exact commit before reporting.
- Reports about Unreal Engine, Epic content, or third-party plugins should identify the relevant upstream component and version.
- A green static CI run does not mean the packaged game or its network security has been fully tested.

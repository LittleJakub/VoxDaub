# Security Policy

## Supported versions

| Version | Supported |
| ------- | --------- |
| 1.1.x   | ✅        |

## Reporting a vulnerability

Please **do not open a public issue** for security problems.

Use GitHub's private vulnerability reporting on this repository:
[Report a vulnerability](../../security/advisories/new). Include a description of the issue, the
affected version and your platform, and steps to reproduce if possible.

You can expect an acknowledgement within a few days. Once the issue is confirmed, a fix is prepared
and released, and credit is given to the reporter unless anonymity is preferred.

## Scope

VoxDaub is an offline audio plug-in: it makes no network connections, has no telemetry and needs no
account or activation. Relevant security topics include unsafe file handling in the exporter, memory
safety bugs in the audio or UI code, and signed-release integrity.

## Release integrity

Windows installers are built from source in this repository's GitHub Actions workflow (see
`.github/workflows/build.yml`); the corresponding source and `CHANGELOG.md` entry are published with
each release tag.

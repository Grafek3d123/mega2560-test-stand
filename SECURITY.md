# Security Policy

## Reporting a Vulnerability

If you discover a security issue in this project, **do not open a public issue**.
Instead, report it privately to the maintainers (e.g. via a private GitHub
security advisory or the contact listed in the repository profile).

Please include:

- affected component (firmware / host tools / CI / Docker image),
- steps to reproduce,
- potential impact,
- suggested fix (if any).

We aim to acknowledge reports within a few business days.

## Supply-chain hardening

This repository treats the CI/CD pipeline as part of the attack surface.

| Control | Status |
|---|---|
| Third-party GitHub Actions pinned by full commit SHA | ✅ |
| CI token least-privilege (`permissions: contents: read`) | ✅ |
| Blocking vulnerability scan (Trivy, `exit-code: 1`) | ✅ |
| SBOM (SPDX) generated and stored as artifact | ✅ |
| Dependabot for actions / docker / pip | ✅ |
| Static analysis (cppcheck, ruff) in CI | ✅ |

### Why pin by SHA, not by tag?

In **March 2026** the `aquasecurity/trivy-action` repository was compromised
(CVE-2026-33634): an attacker published a malicious release and **force-pushed
76 of 77 version tags** to point at malicious commits. A floating tag such as
`@master` or `@v0` — and even a semver tag — would have silently resolved to
the attacker's code on the next run.

Pinning to the full 40-character commit SHA makes the workflow immune to tag
rewriting. Dependabot still keeps the pins up to date via reviewed PRs.

# Code signing status and proposed policy

BOER Crosshair is a new project first released in December 2026. Its existing Windows release is **unsigned**. GitHub Actions verification, hashes and source availability provide provenance evidence, not an Authenticode publisher identity. Do not weaken Windows security to run an untrusted binary.

The project intends to pursue trusted code signing through the SignPath Foundation's open-source program; eligibility is subject to independent review. No approval, certificate, partnership or signing relationship is claimed.

## Proposed release controls, pending enrollment

- Jesse Bohmer (GitHub: Thatboer) is the project owner and intended authorized release reviewer and signing approver. Account MFA and protected source/release workflow changes must be confirmed before enabling any signing process.
- A GitHub-hosted Windows build runs automated core and desktop tests. An unsigned EXE-only artifact must be derived from the reviewed source; no external build outputs are accepted.
- A future SignPath signing request would identify the exact verified build and require a separate manual signing approval. The returned executable must be checked for a valid trusted Authenticode signature, verified product identity, version and signed artifact hash before publication. A failed or unavailable signing process must not silently substitute an unsigned file in a release labelled signed.
- Original source assets are MIT-licensed. Windows system libraries and the statically linked Microsoft compiler runtime retain their own applicable terms.
- The application does not collect or transmit user data; see [Privacy](../PRIVACY.md).

The exact approved certificate attribution, signing provider, release-author roles and enforcement details will be published once eligibility and configuration are confirmed. Existing unsigned releases remain explicitly unsigned.

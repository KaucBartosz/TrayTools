# Code signing policy

**Current status.** TrayTools v0.5.0 is unsigned. The project is preparing to apply to the SignPath Foundation. No acceptance, endorsement or signature is implied. A checksum can detect a changed download but does not authenticate its publisher.

If accepted, releases signed under this program will carry the following attribution.

Free code signing provided by [SignPath.io](https://signpath.io/), certificate by [SignPath Foundation](https://signpath.org/).

## Responsibilities

| Role | Maintainer | Responsibility |
| --- | --- | --- |
| Committer | [KaucBartosz](https://github.com/KaucBartosz) | Maintain source, build scripts and release branches. |
| Reviewer | [KaucBartosz](https://github.com/KaucBartosz) | Review external contributions before merging, including dependency and workflow changes. |
| Approver | [KaucBartosz](https://github.com/KaucBartosz) | Check the source revision, build and artifacts before manually approving each signing request in SignPath. |

This is a single-maintainer project. All team members must use multi-factor authentication on GitHub and SignPath. The automation account may request signatures but must never approve them.

## Release process

The [Windows workflow](https://github.com/KaucBartosz/TrayTools/actions/workflows/windows.yml) compiles the six utilities and TrayTools Manager from source. Pull requests and ordinary pushes run unsigned tests only. Checked-in executables, tests, backups and third-party binaries are outside the signing scope.

After enrollment, the maintainer may request signing from master. First, SignPath signs the seven executables. The build verifies their signatures and product metadata, then packages them with the license using WiX. A separate approval is required for the MSI. The workflow verifies the signed installer and compares the embedded files against the signed build. Publication is a separate manual step.

Use [GitHub Releases](https://github.com/KaucBartosz/TrayTools/releases) for distribution. Each release must identify its signing status and link to this policy and our [privacy policy](PRIVACY.md). For signed releases, check the Digital Signatures tab in Windows file properties for a valid SignPath Foundation signature. Report unexpected files or mismatched hashes to the [maintainer](https://github.com/KaucBartosz) with the release URL and SHA-256. The maintainer will investigate and cooperate with the Foundation on suspected misuse.

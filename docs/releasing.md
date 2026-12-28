# Releasing Swerve

1. Write what changed in `docs/release-notes.md`. Lines starting with `- ` appear in the update window.
2. Commit and push to `main`, and wait for the build to pass.
3. Tag it: `git tag -a swerve-v0.2.1 -m "Swerve 0.2.1" && git push origin swerve-v0.2.1`

GitHub builds, tests, signs and publishes it. Installed copies offer it within an hour, or at once with **Help > Check for Updates**.

Always raise one of the three numbers. Windows ignores an installer whose first three numbers haven't changed.

## Keys

These are GitHub secrets, never files in this repository:

| Secret | What it is |
|---|---|
| `UPDATE_KEY` | Signs updates. Its public half is `UPDATE_PUBLIC_KEY` in `CMakeLists.txt`. If it is lost, installed copies can't update and must be reinstalled by hand. |
| `MAC_CERT_P12`, `MAC_CERT_PASSWORD` | Our own Mac certificate. If it changes, the Mac asks for the Accessibility permission again. |

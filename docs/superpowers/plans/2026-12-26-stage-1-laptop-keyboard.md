# Stage 1: Laptop Keyboard Types on the PC

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Installable Windows and Mac builds of Swerve in which the Mac laptop's keyboard types on the PC while the pointer is on the PC.

**Architecture:** Swerve is a fork of Deskflow. Protocol 1.9 lets a client send key messages to the server; the server sends them to the active screen. On the Mac client, the existing event tap captures keys only while the pointer is elsewhere, controlled by a small platform-independent class, `CaptureGate`.

**Tech Stack:** C++20, Qt 6, OpenSSL, CMake, Win32 hooks, macOS CGEventTap, GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-12-26-swerve-design.md`. Later stages (trackpad, pairing, images, shortcuts, release) get their own plans after the user's laptop test.

## Global Constraints

- App name `Swerve`, app ID `swerve`, bundle ID `io.github.dehyneysj.swerve`, port `24810`.
- Must install beside Deskflow: no shared service, executable, event, settings folder or installer upgrade ID.
- Keep every existing copyright and SPDX line, the GPL-2.0 licence and the OpenSSL exception. State that Swerve is unofficial.
- Never open or edit issues, pull requests or comments on `deskflow/deskflow`.
- Captured input returns to its own computer within 3 seconds of a lost connection, and on five quick Escape presses.
- Input stays local when the pointer is on the computer being used.
- Neither computer re-captures input that Swerve created.
- Commits use the GitHub no-reply address, because the repo is public.

## Review Focus

1. A key held down while the pointer changes screen: released on the old screen, never stuck. (Task 4)
2. Wi-Fi lost while typing: local typing returns within 3 seconds, and resumes remotely only after contact returns. (Tasks 4, 5)
3. A key pressed before capture starts and released after: its release goes to the same place as its press. (Task 4)
4. The laptop disconnects with a key held on the PC: the server releases it. (Task 3)
5. Mac Accessibility permission missing: the app says so and never hides input it cannot send. (Task 5)

---

### Task 1: Swerve identity

**Files:** Modify `CMakeLists.txt`, `deploy/CMakeLists.txt`, `deploy/windows/*`, `deploy/mac/*`, `src/apps/**/CMakeLists.txt`, `src/apps/res/deskflow.plist.in`, `src/lib/common/{Settings.cpp,UrlConstants.h}`, `src/lib/deskflow/ProtocolTypes.h`, `src/lib/gui/dialogs/SettingsDialog.ui`, `README`. Test: `src/unittests/common/SettingsTests.cpp`.

**Produces:** `kAppName == "Swerve"`, `kAppId == "swerve"`, `kDefaultPort == 24810`; binaries `swerve`, `swerve-core`, `swerve-daemon`.

- [ ] Configure and build unmodified code locally; run all tests to record a baseline.
- [ ] Add a failing test: default `Settings::Core::Port` is `24810` and `kAppName` is `"Swerve"`.
- [ ] Change names, IDs and port. Generate a new Windows installer upgrade GUID. The installer must close only `swerve*.exe`.
- [ ] Turn off the update check by default, since it queries Deskflow's server.
- [ ] Translations and icon themes still load under the new ID.
- [ ] README: what Swerve is, "unofficial, based on Deskflow", credits and licence.
- [ ] Build, run all tests, commit.

### Task 2: GitHub repo and installers

**Files:** Modify `.github/workflows/continuous-integration.yml`; remove upstream-only workflows (Sonar, CodeQL, comment, Valgrind).

- [ ] Limit the build matrix to `windows-2022-x64`, `macos-arm64` and `macos-x64`, on pushes to `main` and `v*` tags. Drop notarization, FreeBSD and Flatpak jobs.
- [ ] Ad-hoc sign the Mac app so it opens on Apple silicon.
- [ ] Create public repo `Dehyneysj/Swerve`, push `main`, and confirm all three jobs pass and upload installers.

### Task 3: Protocol 1.9 and server routing

**Files:** Create `src/lib/server/ClientProxy1_9.{h,cpp}`, `src/lib/client/ServerProxy1_9.{h,cpp}`. Modify `ProtocolTypes.h`, `ClientProxyUnknown.cpp`, `Client.cpp`, `Server.{h,cpp}`, `PrimaryClient.{h,cpp}`, `MSWindowsDesks.cpp`, `MSWindowsHook.cpp`, `Computer.cpp`. Tests: `ClientProxyTests.cpp`, `ServerProxyTests.cpp`, `ServerTests.cpp`.

**Produces:**
- `void ServerProxy1_9::sendKeyDown(KeyID, KeyModifierMask, KeyButton, const std::string &lang)`, plus `sendKeyRepeat(..., int32_t count, ...)` and `sendKeyUp(KeyID, KeyModifierMask, KeyButton)`; same wire format as 1.8's server-to-client messages.
- `void Server::onRemoteKeyDown(BaseClientProxy *from, KeyID, KeyModifierMask, KeyButton, const std::string &)`, plus `onRemoteKeyRepeat` and `onRemoteKeyUp`.
- `void PrimaryClient::injectKeyDown/injectKeyRepeat/injectKeyUp(...)`, and `injectAllKeysUp()`.
- `kSwerveInputTag` (`ULONG_PTR`), set as `dwExtraInfo` on every `SendInput`.

- [ ] Failing tests: a 1.9 client's `DKDL`, `DKRP` and `DKUP` bytes reach the server with the same id, mask, button and count; a 1.8 client sending them is still rejected.
- [ ] Failing tests for routing: active is primary → injected there; active is the sender → dropped; sender disconnects with keys held → those keys are released; the active screen changes with keys held → released on the old screen.
- [ ] Implement. `PrimaryClient::keyDown` keeps ignoring the PC's own keys, so local typing is not doubled.
- [ ] Hooks pass tagged events through without reporting them. Without this, injected keys would loop.
- [ ] Raise the minor version to 9. A mismatched version reports "both computers need the same version of Swerve".
- [ ] Build, run all tests, commit.

### Task 4: CaptureGate

**Files:** Create `src/lib/deskflow/CaptureGate.{h,cpp}`. Test: `src/unittests/deskflow/CaptureGateTests.{h,cpp}`.

**Produces:**
```cpp
class CaptureGate {
public:
  enum class Route { Local, Remote };
  void setConnected(bool);        // handshake finished with a 1.9 server
  void setPointerHere(bool);
  void heardFromServer(double now);
  Route keyDown(KeyButton, bool isEscape, bool isRepeat, double now);
  Route keyUp(KeyButton);
  bool isCapturing(double now) const;
  std::vector<KeyButton> takeReleases(); // remote keys that must now be released
};
```
Constants: contact lost after `2.5` s; five Escapes within `2.0` s.

- [ ] Failing tests:
  - Not connected, or pointer here → `Local`. Connected and pointer away → `Remote`.
  - `keyUp` follows its own `keyDown`, even if capture changed in between.
  - 2.5 s without contact → `Local`, and held remote keys appear in `takeReleases()`. New contact → `Remote` again.
  - Five Escapes in 2.0 s → `Local` until the pointer next comes back to this computer. Auto-repeat does not count. Four, or five spread over more than 2.0 s, change nothing.
  - Pointer returns with keys held → releases reported once.
- [ ] Implement, guarded by a mutex because the Mac event tap runs on its own thread. Run tests, commit.

### Task 5: Mac client capture

**Files:** Modify `OSXComputer.{h,mm}`, `OSXKeyState.cpp`, `IPlatformComputer.h`, `Computer.{h,cpp}`, `Client.{h,cpp}`, `ServerProxy.cpp`, `deskflow-gui.cpp`.

**Consumes:** Task 3 senders, Task 4 `CaptureGate`.

- [ ] Every event Swerve posts on the Mac carries `kSwerveInputTag` in `kCGEventSourceUserData`; the tap returns tagged events unchanged.
- [ ] `handleCGInputEventSecondary`: key and modifier events ask `CaptureGate`. `Remote` → `onKey` and hide the event. `Local` → return it. Mouse and trackpad events are always returned in this stage.
- [ ] `Client` listens for key events from its computer and calls the Task 3 senders. Every server message calls `heardFromServer`. Disconnecting calls `setConnected(false)`.
- [ ] Keepalive every 1 second, and a connection counts as dead after 9 seconds, as before.
- [ ] Client mode asks for Accessibility permission and shows a clear message without it. Capture stays off until it is granted.
- [ ] While the pointer is on the PC, log and show which Mac app is blocking the keyboard, using `getSecureInputApp()`.
- [ ] Build on GitHub for both Mac types, run all tests there, commit.

### Task 6: Hand over the test build

**Files:** Create `docs/testing-stage-1.md`.

- [ ] Windows end-to-end check on this PC: run the server core, connect a scripted 1.9 client, send keys to a test window, and confirm each arrives exactly once.
- [ ] Download the installers from the passing build and check the Windows one installs beside Deskflow. Ask before installing on the user's PC.
- [ ] Write the test guide: install, permissions, connect, then check fast typing, held keys while crossing, Wi-Fi off while typing, five Escapes, and a password box.
- [ ] Stop and wait for the user's results before planning stage 2.

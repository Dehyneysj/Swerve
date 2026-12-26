# Swerve: design

"Swerve" is a working name. Status: waiting for approval. Nothing is built yet.

Items marked **(my call)** were chosen by Claude, not requested. Change any of them.

## What this is and why

A modified copy of Deskflow for one Windows PC and one Mac laptop. The laptop
sits in the middle of the desk so its keyboard is directly in front of the
user. The mouse is plugged into the PC. Deskflow only lets the server's
keyboard and mouse control things, so that setup is not possible today without
buying an adapter.

With Swerve, any keyboard, mouse or trackpad on either computer controls
whichever screen the pointer is on. The server only decides the layout.

## Goals

1. Use any input device on either computer, all at once.
2. Typing always follows the pointer.
3. Easy pairing, and trust choices that can be changed later.
4. Reliable image copying, one image at a time, with clear feedback.
5. Same look and layout editor as Deskflow.
6. Windows and Mac installers released on GitHub.

Nice to have, dropped if they cause trouble: matching shortcuts and Windows key.

## Not in the first version

- Copying several files at once, or files that are not images
- Linux releases (the Linux code stays, but is not built or tested)
- More than two computers (not deliberately broken, but not tested)
- Working with official Deskflow on the other computer; both need Swerve
- Automatic updates

## What would make it a failure

- The laptop's keyboard gets stuck and will not type on the laptop
- Keys stay held down after crossing between screens
- A connection or copy fails without saying why
- An unknown computer can connect without being approved

## Approaches considered

1. **Copy Deskflow and add to it. Chosen by the user.** One app, same look,
   existing edge switching and clipboard. Official updates must be merged by hand.
2. **Official Deskflow plus a helper app.** Less work, but two apps, possible
   clashes, and no fix for pairing.
3. **New app from scratch.** Full freedom, but rebuilds years of working code.

## How it behaves

### Shared input

- The server owns the layout and knows which screen has the pointer.
- If the pointer is on the computer being typed on, input stays local. It is
  not sent over the network and back.
- If the pointer is on the other computer, input is captured, hidden from the
  local computer, and sent across.
- The laptop trackpad moves the same pointer and can cross screen edges both
  ways. When it moves the pointer on the Mac, the Mac reports the position so
  the PC mouse continues from there rather than jumping.
- Two devices used together act on the same pointer. The latest movement wins.
- On crossing, any held keys and buttons are released on the old screen. While
  a mouse button is held, the pointer does not cross (Deskflow's existing rule).
- If the connection drops, captured input returns to its own computer within
  3 seconds. **(my call)**
- Pressing Escape five times quickly also returns input to its own computer,
  even if the app thinks it is still connected. **(my call)**
- macOS blocks keyboard capture while a password box is active. Swerve shows a
  notice when that happens instead of silently failing.
- Neither computer may re-capture input that Swerve itself created.

### Pairing and trust

1. Both computers list each other when they are on the same network. A typed
   address still works when discovery is blocked. Spaces are removed from it.
2. Choosing a computer shows the same 6-digit code on both. The user confirms
   on both.
3. The new computer is added to the layout, ready to be dragged into place.

- A computer is recognised by its security certificate, not its name or
  address, so a renamed laptop does not appear twice.
- A "Paired computers" list shows each one with Remove, and shows declined
  computers with Allow. No is never permanent, and Yes can be undone.
- A declined computer does not keep raising popups. It waits in the list.
- Removing a computer disconnects it immediately.
- Failure messages name the cause and the next step: not paired, not in the
  layout, not found, wrong version, or timed out.
- The code exchange must commit to random values before revealing them. A code
  made only from the two fingerprints could be forged by trying many
  certificates.

### Copying

- Images are sent as PNG (lossless) and converted to each system's own format.
- Works for screenshots, "Copy image" in apps, and one image file copied from
  Explorer or Finder. A copied file arrives as a picture that can be pasted.
- PNG, JPEG, BMP, GIF (first frame), WebP and HEIC, where the source system can
  read them. **(my call)**
- The limit is 100 MB after compression. **(my call)**
- A small popup shows a thumbnail, or the first few words of text, then
  "Ready on <computer>" or the reason it failed. It can be turned off.
- The popup does not show content the source app marks as private, such as a
  password copied from a password manager.
- A large image must not delay the pointer or typing while it is sent.
- Copying several files says "Only one image at a time for now".

### Shortcuts (nice to have)

- Ctrl+C, X, V, Z, A and S work as Cmd on the Mac. Cmd versions work as Ctrl on
  the PC. The normal shortcuts on each computer keep working. **(my call)**
- In Mac terminal apps, Ctrl keeps its normal meaning, since Ctrl+C stops the
  running program.
- A tap of the Windows or Cmd key opens Start on the PC and shows the Dock on
  the Mac.
- One switch turns all of this off.

## How it fits the code

- **Messages:** new client-to-server messages carry keys, buttons, wheel,
  movement and pointer position. They feed the existing `Server::onKeyDown`,
  `onMouseDown` and related functions, which already send input to the active
  screen.
- **Capture:** `MSWindowsComputer` and `OSXComputer` choose between capturing
  and creating input using `m_isPrimary`. Both need to be able to do both.
  This is the riskiest part.
- **Trust:** `MainWindow::handlePeerFingerprint` keeps a declined list in memory
  until restart. That is the current fingerprint bug.
- **Clipboard:** new image handling sits beside the existing Bitmap format. The
  size check is in both `Client.cpp` and `Server.cpp`.
- Swerve uses its own name, app ID, settings folder and port (24810)
  **(my call)**, so it does not overwrite Deskflow. It warns if Deskflow is
  running, since both would try to capture input.

## Releases

- The public GitHub repo keeps Deskflow's history, licence (GPL-2.0 with the
  OpenSSL exception) and credits, and states that it is an unofficial version.
- Nothing is posted to the official Deskflow project. Its `AGENTS.md` forbids
  automated pull requests, issues and comments.
- GitHub Actions builds the Windows x64 installer and Mac versions for Apple
  silicon and Intel.
- There is no paid Apple certificate, so the Mac shows a warning on first open
  and needs approval in Privacy & Security. The app also needs Accessibility
  permission, and possibly Input Monitoring and Local Network. The first-run
  screen walks through each one.
- Mac permissions may need granting again after an update. A fixed self-signed
  certificate may avoid that; this needs testing.
- Windows may also show a warning because the installer is unsigned.

## Build order

1. Rename the copy and get both installers building on GitHub.
2. Laptop keyboard types on the PC. **Stop here for a test on the real laptop.**
3. Laptop trackpad, crossing edges, and the safety rules.
4. Pairing and the Paired computers list.
5. Image copying and the popup.
6. Shortcuts.
7. Public release, only after the user has tested both versions.

## Testing

- Automated tests for messages, pairing, trust changes, size limits and image
  conversion, plus Deskflow's existing tests.
- Checks on the real PC and laptop: fast typing, held keys while crossing,
  Wi-Fi turned off mid-typing, sleep and wake, password boxes, and copying a
  screenshot, a browser image and an image file in both directions.
- Claude cannot run the Mac version from this PC. The user does those checks.

## Left to the builder

Message formats, discovery method, class structure, popup styling within
Deskflow's existing look, and how the self-signed certificate is stored.

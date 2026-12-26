# Testing stage 1: the laptop's keyboard

This version adds one thing to Deskflow: the laptop's own keyboard types on whichever screen the pointer is on. The PC is the server and the Mac is the client.

Not in this version yet: the trackpad moving the pointer onto the PC, the PC's keyboard and mouse taking over from the laptop's trackpad, easier connecting, changing a fingerprint answer, and better image copying.

## Set up

1. Quit Deskflow on both computers. Two of these programs running at once will fight over the mouse. Swerve keeps its own settings, so Deskflow is unchanged and you can go back to it.
2. **PC:** open the `.msi` file and install. If Windows shows a blue warning, choose **More info**, then **Run anyway**. The warning appears because the test version isn't signed. If Windows asks about network access, allow private networks.
3. **Mac:** use the Apple silicon file if **Apple menu > About This Mac** says M1 or later, or the Intel file if it says Intel. Open the `.dmg` and drag Swerve to Applications.
4. **Mac:** open Swerve. macOS will refuse the first time. Go to **System Settings > Privacy & Security**, scroll down and choose **Open Anyway**.
5. **Mac:** when asked, go to **System Settings > Privacy & Security > Accessibility** and turn on Swerve, then open it again. If a newer test version doesn't work later, remove Swerve from that list with the minus button and add it again.
6. **PC:** choose **Use this computer's keyboard and mouse**. Open **Configure Server**, drag a new computer to the side where the laptop sits, and give it exactly the name the Mac shows next to **This computer's name**. Press **Start**.
7. **Mac:** choose **Use another computer's mouse and keyboard**, type the PC's IP address (the PC's window shows it), and press **Connect**.
8. Each computer asks whether to trust the other. Compare the pictures and choose **Yes** on both. Both are needed: without the PC's Yes, the laptop's keyboard stays on the laptop.

## Try these

| # | Do this | What should happen |
|---|---|---|
| 1 | Pointer on the PC, a text box open. Type on the laptop. | Text appears on the PC only. |
| 2 | Pointer on the laptop. Type on the laptop. | Text appears on the laptop only. |
| 3 | Pointer on the PC. Type fast on the laptop for a minute, with capitals and symbols. | Nothing missing, doubled or out of order. |
| 4 | Hold a letter on the laptop and move the pointer from the PC to the laptop, then let go. | The letter stops repeating on the PC. No key stays stuck on either computer. |
| 5 | Do the same with Shift, then type normally on both. | Neither computer acts as if Shift is still held. |
| 6 | Pointer on the PC. Turn off the laptop's Wi-Fi using its trackpad, and type. | Within about 3 seconds typing goes to the laptop again. |
| 7 | Turn Wi-Fi back on and wait for it to reconnect. | Typing on the PC works again. |
| 8 | Pointer on the PC. Press Escape five times within two seconds on the laptop. | The keyboard returns to the laptop until the pointer next visits the laptop. |
| 9 | Click in a password box on the laptop, move the pointer to the PC and type. | Typing stays on the laptop, and Swerve shows a message saying which app is the reason. |
| 10 | Type on the PC's own keyboard with the pointer on each screen. | It follows the pointer, as in Deskflow. |

Volume and brightness keys always stay on the laptop in this version.

## Report back

For anything that goes wrong, note its number, what happened instead, and roughly when. If something is badly stuck, quit Swerve on the laptop: its keyboard returns at once.

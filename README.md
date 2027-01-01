<p align="center"><img src="Resources/DisplayKit.png" width="104" alt="DisplayKit icon"></p>

# DisplayKit · 0.5.0 beta

[![macOS](https://github.com/antoniocab/DisplayKit/actions/workflows/macOS.yml/badge.svg)](https://github.com/antoniocab/DisplayKit/actions/workflows/macOS.yml) [![MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

[English](README.md) · [Español](README.es.md) · [Contributing](CONTRIBUTING.md) · [Report an issue](https://github.com/antoniocab/DisplayKit/issues/new/choose)

DisplayKit is a macOS menu bar utility that remembers a custom EDID and video mode for each external display. It can apply those settings at login and when a display connects. The helper exits after checking your displays. macOS listens for the next connection.

**Experimental.** Designed for Apple silicon and built for macOS 15 or later. EDID overrides and virtual displays rely on private APIs that may change. Local builds are ad hoc signed and are not notarized.

## Paper Mode

Choose a display in the menu bar, open **Paper Mode** and select Paper, Color, Sunset, Amber, Ember or Red. Adjust warmth, dimming, cotton texture, grayscale and matte finish for each preset. Use **Reset Preset** to undo your adjustments or **Off** to disable the effect and schedule for that display.

- **Daily Schedule** switches between four time slots. Set the times in ascending order. Selecting a preset manually disables the schedule.
- Press **⌃⌥⌘Esc** to pause the effects across displays and press again to resume. You can change or disable this shortcut. Quitting removes the effects and stops the schedule. Reopening the app restores your saved choices.
- Displays must be uniquely identifiable and outside a mirror set. The experimental filters use private QuartzCore APIs. If unavailable, DisplayKit offers basic tinting without grayscale. Paper Mode does not capture your screen or modify EDID, ICC profiles or video modes.

## Get the source

Clone the repository and enter the project folder.

```sh
git clone https://github.com/antoniocab/DisplayKit.git
cd DisplayKit
```

## Build and launch

Install the Xcode Command Line Tools, then run these commands from the project root.

```sh
./build.sh
open build/DisplayKit.app
```

Look for the monitor icon in the menu bar. Quit any previous build before opening a new one. Keep the app in its final location before enabling automation.

DisplayKit uses the first supported language in your macOS preferences and defaults to English if neither language is listed. Choose **Language → English**, **Español** or **Use System Language**. Reopen the menu to see the change. System dialogs may follow macOS language settings.

## Set up a display

1. Connect the display in extended mode. Quit other EDID utilities. Keep a second display available for recovery.
2. Select your display and choose **EDID → Export Current EDID** to back up the current reading. It may include a previously applied override.
3. Choose **EDID → Import .bin Profile** and select an EDID for your specific unit. DisplayKit checks the header, length, checksums and identity. Importing another profile removes the previous automation rule for this display.
4. Choose **Test EDID**. Confirm only if the picture looks right. Without confirmation, DisplayKit attempts to revert the change after 20 seconds.
5. Choose the desired resolution and refresh rate under **Standard Resolutions** or **HiDPI** and confirm. “Auto” means macOS manages the refresh rate.
6. Click **Save Current Profile** in the main panel and confirm. The button is disabled when the current mode matches the profile. An orange indicator marks unsaved changes. **Apply and Quit** applies the saved profiles and closes the interface.
7. In the main menu, enable **Apply and Quit → Apply at Login and on Display Connection**. To run once, choose **Apply Now and Quit**. This closes the menu app and any virtual displays it owns.

With automation enabled, new profiles take effect on the next event. The separate EDID-only wake option requires the menu app to be open and skips displays managed by the trigger.

Use **⏻** beside the gear, **Settings → Quit DisplayKit** or **⌘Q** to quit without saving or applying profiles. Automation stays registered. If virtual displays are active, DisplayKit asks before disconnecting them.

## Compatibility and limitations

After updating DisplayKit, open the app once in its final location to refresh the registered worker. The worker applies the mode to the current login session, verifies five consecutive readings and exits. Each pass allows up to three mode changes per display.

- DisplayKit checks EDID vendor, product and serial number. It skips ambiguous matches and mirrored displays. Two displays reporting the same identity cannot have separate profiles.
- Profiles store logical size, pixel dimensions and refresh rate. The mode must be available in macOS after applying the EDID. A difference of less than 0.02 Hz is allowed for rounding.
- The user agent is registered at `~/Library/LaunchAgents/local.antoniocab.DisplayKit.auto.plist`. An external IOKit event starts a check of all saved profiles. Some adapters keep their service active when HDMI is unplugged, so reconnecting or waking the Mac may not trigger a check.
- The menu shows the latest result. If the helper cannot confirm the mode, it attempts to roll back its changes. A successful macOS reading does not guarantee a visible picture.
- The original workflow was tested with an M4 Mac and an LG UltraGear at 2560 × 1440 and 144 Hz. Multi-profile tests use simulated displays. Reports from other setups are welcome.

## Recovery and removal

If the picture disappears, use your built-in display to disable **Apply and Quit → Apply at Login and on Display Connection** before reconnecting the cable. Choose **EDID → Restore EDID and Disable Automation** for the affected display. DisplayKit applies a temporary override without writing to the monitor’s physical memory.

Remove saved profiles from the main **Apply and Quit** menu even when the display is disconnected. Removing the last profile unregisters the agent. Disable automation and **Open at Login** before moving or deleting the app.

## Privacy

Profiles are stored in `~/Library/Application Support/DisplayKit/Profiles.plist`. Imported and confirmed EDIDs can also appear in local preferences. Use **Forget Imported Profile** to remove them. Keep these files and monitor identifiers out of public issues. Builds do not require personal EDIDs.

## Advanced HiDPI

Open **Display Options → Advanced HiDPI** and check the logical sizes you want to request. To add another size, enter its width and height in whole numbers and click **Add**. Uncheck an entry to remove it. Checkboxes represent scaling requests. Availability and refresh rates reflect the modes macOS currently offers.

1. Click **Apply Scaling**, review the changes and authorize as an administrator. This affects all displays of the same vendor and model for all users on this Mac.
2. Reconnect the display and reopen the panel. Restart if needed. Enable HiDPI and select an available size and refresh rate. macOS may omit some modes.
3. To roll back, choose **Undo Last Change** or **Restore Original** in the editor. Review the selection and click **Apply Scaling**. For a disconnected monitor, use **Settings → Displays → Restore Original Scaling** from another display. Reconnect after restoring.

The original is the profile present before the first edit in DisplayKit. If there was none, restoring removes the added override. Changes persist after quitting or deleting the app. Restore before uninstalling. Scaling files and backups live under `/Library/Displays/Contents/Resources/Overrides` and `/Library/Displays/.DisplayKit`. DisplayKit only edits compatible scaling-only files. Profiles with EDID or other settings are left alone. Scaling leaves EDID and saved Apply and Quit modes unchanged.

## Other features

- **Virtual HiDPI Displays** creates an additional desktop at your requested size and rate. Choose it as a source under **Mirroring** on the physical display. macOS can reject a combination or change the physical refresh rate.
- **Desktop Profiles** saves extended display layouts and modes. The optional Control + Option + Command + 1, 2 or 3 shortcuts require the same set of displays.
- **Picture in Picture** and **Window Capture** use ScreenCaptureKit and require screen recording permission. DisplayKit processes video locally, up to 1920 pixels on the long side. You can rotate, flip, stretch or enlarge the video. No files are recorded or sent over the network.
- **Software Dimming and Tint** uses overlays. These settings do not adjust the physical backlight or calibrate the panel.

## Tests and distribution

```sh
Tests/check.sh
build/DisplayKit.app/Contents/MacOS/DisplayKit --list
./build.sh --public
```

The distribution archive is written to `build/DisplayKit.zip`. Tests check simulated profiles, translations, signing and packaging. See [Contributing](CONTRIBUTING.md) for hardware checks.

## Author and license

DisplayKit © 2026 [antoniocab](https://github.com/antoniocab). Distributed under the [MIT license](LICENSE). Keep the copyright and license notices in copies or substantial portions of the software.

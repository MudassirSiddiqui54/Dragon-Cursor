# Dragon Cursor for KDE Plasma

**Desktop Dragon** is a native KWin effect. A dragon follows your pointer across the desktop and Plasma panels. When the pointer rests or moves over an app, the dragon flies on its own behind your windows. You can keep your current wallpaper.

[**Download Dragon Cursor as a ZIP**](https://github.com/MudassirSiddiqui54/Dragon-Cursor/archive/refs/heads/main.zip) · [Update](#update) · [Uninstall](#uninstall) · [Build from source](#build-from-source)

![Desktop Dragon settings preview with Midnight selected at 75% size and 85% opacity](docs/settings.png)

## Check compatibility first

The included **v1.2.0** binaries target **Arch Linux x86-64, KDE Plasma Wayland, KWin 6.8.3**. Open Konsole and run these three commands.

```bash
kwin_wayland --version
uname -m
echo "$XDG_SESSION_TYPE"
```

You should see `kwin 6.8.3`, `x86_64`, and `wayland`. The version that matters is **KWin**. Native effect plugins load inside the compositor and depend on its exact version. If your version differs, skip this binary and use a build made for your KWin version.

## Install from the ZIP

1. Click **Download Dragon Cursor as a ZIP** above or choose **Code → Download ZIP** on GitHub.
2. Open **Downloads** in Dolphin. Right-click `Dragon-Cursor-main.zip` and select **Extract → Extract here**.
3. Open the extracted **Dragon-Cursor-main** folder. You should see `install.sh`, `SHA256SUMS`, `plugins`, `configs`, and `source` together. If you see another folder, open it first.
4. Press **F4** in Dolphin to open a terminal in that folder. Run the following command.

```bash
bash install.sh
```

The installer checks the KWin version, CPU architecture, and both plugin checksums. Enter your password when `sudo` prompts you. The password stays invisible as you type. Look for **Desktop Dragon 1.2.0 installed**.

5. Save your work, **log out of Plasma, and log back in**.
6. Open **System Settings**, search for **Desktop Effects**, then search the effects list for **Desktop Dragon**. Check its box and click **Apply**.

The installation is system-wide. Each user can enable the effect separately. Once enabled, KWin loads it at login. You can delete the extracted folder after installation.

## Customize

Click the **configure button** beside **Desktop Dragon** in Desktop Effects. Use the preview to check your choices, then click **Apply** or **OK**. **Defaults** restores the original appearance.

| Setting | Choices | Default |
| --- | --- | --- |
| Size | 40–150% | 100% |
| Opacity | 25–100% | 100% |
| Color | Original, Charcoal, Midnight, Forest, Oxblood | Original |

The effect caps animation at 60 FPS. It runs inside KWin without a separate background service. Free flight continues while the pointer rests, so the animation still uses power. To pause it completely, uncheck **Desktop Dragon** and click **Apply**.

## Update

1. Disable **Desktop Dragon** and click **Apply**. Close System Settings.
2. Check the KWin version again. Download and extract the latest ZIP into a fresh folder.
3. Open the new folder, press **F4**, and run `bash install.sh`.
4. Log out and back in, then enable **Desktop Dragon** again. Your saved appearance settings carry over.

## Uninstall

Uncheck **Desktop Dragon**, click **Apply**, and close System Settings. Run these commands in Konsole to remove both installed plugins.

```bash
sudo rm -f -- /usr/lib/qt6/plugins/kwin/effects/plugins/desktopdragon.so
sudo rm -f -- /usr/lib/qt6/plugins/kwin/effects/configs/kwin_desktopdragon_config.so
```

Log out and back in. To also delete your personal size, opacity, and color preferences, run this optional command.

```bash
rm -f -- "${XDG_CONFIG_HOME:-$HOME/.config}/desktopdragonrc"
```

## Troubleshooting

- **The terminal says it cannot find install.sh.** Run `ls`. Open the folder containing `install.sh` and press **F4** there.
- **A checksum fails.** Download and extract a fresh copy. Keep the two plugin folders and `SHA256SUMS` together.
- **The effect or settings button is missing.** Verify the installer reported success, log out and back in, then open Desktop Effects with `kcmshell6 kcm_kwin_effects`. Search for **Desktop Dragon**, including disabled effects.
- **The dragon disappears behind a window.** The dragon is drawn on the desktop layer. Minimize the window or show the desktop to see it.
- **Plasma cannot start after enabling the effect.** Press **Ctrl + Alt + F3**, sign in as your normal user, and run the command below to disable it for your next login. You can also run the two uninstall commands above from that console.

```bash
kwriteconfig6 --file kwinrc --group Plugins --key desktopdragonEnabled false
```

## Build from source

The source targets KWin **6.8.3**. A different KWin release may require API changes and retesting. On an Arch system with matching KWin development files, install the build dependencies you need.

```bash
sudo pacman -S --needed base-devel cmake extra-cmake-modules qt6-base qt6-declarative qt6-svg kcmutils kcoreaddons kconfig kwindowsystem vulkan-headers
```

From the repository root, build the effect and its settings module, then run the offscreen tests.

```bash
cmake -S source -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

The tests cover motion, simulated pointer transitions, scene ordering, rendering, and saving and restoring settings. Live compositor behavior depends on your Plasma setup.

To install your own build, disable the effect, close System Settings, and run `sudo cmake --install build`. Log out and back in before enabling it. The ZIP installer uses the prebuilt files in `plugins/` and `configs/`.

## License and credits

The original native KWin integration is licensed under the [MIT License](LICENSE). The dragon artwork originates from GifHaas's [original Flash dragon](https://www.deviantart.com/gifhaas/art/Dragon-8681899); the browser port is credited to Gerard Ferrandez. See [Third-party notices](THIRD_PARTY_NOTICES.md) for the matching CodePen example, upstream credits and license scope.

The project license does not cover third-party dragon artwork, previews of it, or bundled plugins incorporating it. Redistribution permission for the artwork has not been verified. Please review the third-party notices before redistributing the package.

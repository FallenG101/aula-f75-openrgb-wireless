# F75 Wireless for OpenRGB

Control the AULA F75 Pro over its **2.4 GHz USB receiver** directly from the OpenRGB desktop app. The plugin handles all 80 keys and Smooth rendering inside OpenRGB.

**[Download F75 Wireless 0.1.0 for Windows x64](https://github.com/FallenG101/aula-f75-openrgb-wireless/raw/refs/heads/main/downloads/F75Wireless-0.1.0-win64.zip)** · [Checksums](SHA256SUMS.txt) · [Build and test](DEVELOPMENT.md)

Experimental community plugin for **OpenRGB 1.1 · API 5 · Qt 6.8.3**. OpenRGB loaded the DLL and registered the keyboard in an isolated Windows test. Wireless output was simulated. Physical lighting, Effects playback, reconnects and battery life still need hardware testing.

## Install

1. Extract the ZIP. If you used the tray bridge, choose **Exit** from its tray menu and disconnect the saved SDK client on port 6743. Keep your usual OpenRGB service on 6742.
2. In OpenRGB, open **Settings → Plugins → Install Plugin**, select **F75Wireless.dll** and enable **F75 Wireless**.
3. Plug in the receiver, unplug the keyboard cable, switch to 2.4 GHz and wake the keyboard. Check **Settings → F75 Wireless** for receiver status. The keyboard entry can appear before the receiver is ready.
4. Under **Devices**, select **AULA F75 Pro (2.4 GHz)** and try a solid color. Then select the new keyboard entry in Effects. Active effects can overwrite manual colors.
5. Once it works, move the old bridge shortcut out of the Windows Startup folder (Win+R, then shell:startup). Remove the saved 6743 connection to prevent duplicate entries.

## Compatibility and recovery

The plugin checks for a single receiver with USB ID 3554:FA09, revision 3000, interface 1, usage FF02/0002, a matching HID descriptor and a checksummed model CD reply. Other variants and Bluetooth are untested. The plugin uses temporary lighting commands and refreshes complete frames. Smooth mode uses up to eight colors per frame, so complex gradients can lose detail.

An external SDK client reported zero devices during isolated testing. Use the desktop device list. If typing becomes unreliable or lighting stalls, disable the plugin and restart OpenRGB. To roll back, restore the [legacy bridge v0.2.3-rc.1](https://github.com/FallenG101/aula-f75-openrgb-wireless/releases/tag/v0.2.3-rc.1), its startup shortcut and the 6743 connection.

[Changelog](CHANGELOG.md) · [GPL-2.0-or-later](LICENSE-GPL-2.0.txt) · [Previous bridge source and research credits](https://github.com/FallenG101/aula-f75-openrgb-wireless/tree/024c1182d3b731a3684618f65e1ec0aed071d2f0)

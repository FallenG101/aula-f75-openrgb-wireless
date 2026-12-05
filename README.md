# F75 Wireless for OpenRGB

Control the AULA F75 Pro over its **2.4 GHz USB receiver** directly from the OpenRGB desktop app. The plugin handles all 80 keys and Smooth rendering inside OpenRGB.

**[Download F75 Wireless 0.1.0 for Windows x64](https://github.com/FallenG101/aula-f75-openrgb-wireless/raw/refs/heads/main/downloads/F75Wireless-0.1.0-win64.zip)** · [Checksums](SHA256SUMS.txt) · [Build and test](DEVELOPMENT.md)

Experimental community plugin for **OpenRGB 1.1 · API 5 · Qt 6.8.3**. OpenRGB loaded the DLL and registered the keyboard in an isolated Windows test. Wireless output was simulated. Physical lighting, Effects playback, reconnects and battery life still need hardware testing.

## Install

1. Download and install OpenRGB 1.1 for Windows x64 from [OpenRGB releases](https://openrgb.org/releases.html). Download the [F75 Wireless ZIP](downloads/F75Wireless-0.1.0-win64.zip?raw=true).
2. Plug the keyboard's USB receiver into your PC. Unplug the keyboard cable,
   set the keyboard switch to 2.4 GHz and press a key to wake it.
3. In File Explorer, right-click the F75 Wireless ZIP and choose **Extract All**.
   Open the extracted folder and locate **F75Wireless.dll**.
4. Open OpenRGB and go to **Settings → Plugins → Install Plugin**.
   Select **F75Wireless.dll** from the extracted folder and enable F75 Wireless.
5. Go to **Settings → F75 Wireless** and look for "Receiver ready" or
   "Wireless lighting active". If it says "Waiting", press a key and check
   that the keyboard switch is set to 2.4 GHz.
6. Open **Devices**, choose **AULA F75 Pro (2.4 GHz)** and try a solid color.
   Keep OpenRGB running while using wireless lighting.

## Compatibility and recovery

The plugin checks for a single receiver with USB ID 3554:FA09, revision 3000, interface 1, usage FF02/0002, a matching HID descriptor and a checksummed model CD reply. Other variants and Bluetooth are untested. The plugin uses temporary lighting commands and refreshes complete frames. Smooth mode uses up to eight colors per frame, so complex gradients can lose detail.

An external SDK client reported zero devices during isolated testing. Use the desktop device list. If typing becomes unreliable or lighting stalls, disable the plugin and restart OpenRGB.

[Changelog](CHANGELOG.md) · [GPL-2.0-or-later](LICENSE-GPL-2.0.txt) · [Previous bridge source and research credits](https://github.com/FallenG101/aula-f75-openrgb-wireless/tree/024c1182d3b731a3684618f65e1ec0aed071d2f0)

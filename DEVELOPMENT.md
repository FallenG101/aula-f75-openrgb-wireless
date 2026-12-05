# Building F75 Wireless

Use Windows x64 with a VS 2022 x64 developer prompt, Windows SDK and Qt 6.8.3 MSVC x64. Run plugin/build.cmd from the checkout. The script also recognizes a portable compiler under tooling/msvc. Set QT_ROOT to your Qt kit directory or place it at tooling/6.8.3/msvc2022_64.

Prepare these headers in tooling before compiling.

- [OpenRGBPluginInterface.h](https://raw.githubusercontent.com/CalcProgrammer1/OpenRGB/release_1.1/OpenRGBPluginInterface.h)
- [RGBControllerInterface.h](https://raw.githubusercontent.com/CalcProgrammer1/OpenRGB/release_1.1/RGBController/RGBControllerInterface.h)
- [nlohmann/json.hpp](https://raw.githubusercontent.com/nlohmann/json/v3.11.3/single_include/nlohmann/json.hpp) in tooling/nlohmann
- Create tooling/filesystem.h with two lines, `#include <filesystem>` and `namespace filesystem = std::filesystem;`.

The build produces plugin/F75Wireless.dll. OpenRGB supplies the running process's hidapi-hotplug.dll. The plugin uses the API 5 virtual controller callbacks and a single worker for the physical receiver. The worker retains the newest frame, waits at least 15 ms between reports and after each frame, and limits sustained output to 60 reports per second and 10 frames per second.

## Isolated smoke test

Install OpenRGB 1.1 at C:\Program Files\OpenRGB. Copy the DLL to tooling/test/plugins and create tooling/test/OpenRGB.json with this content.

```json
{"Plugins":{"plugins":[{"name":"F75 Wireless","enabled":true}]}}
```

Run `python plugin/verify.py` with Python 3.12. This launches an isolated desktop session with hardware detection and autoconnect disabled. It tests registration, generates a solid frame, a red Escape key on black and an 80-color input, checks simulated reports and terminates its test process. Keep F75_PLUGIN_MOCK and F75_TEST_OUTPUT unset during ordinary use.

Tested on OpenRGB 1.1 commit 8e16de2. The three patterns produced 1, 7 and 8 checksummed reports. Manual hardware checks should cover every key, typing during animation, sleep, receiver reconnection, disabling and reloading the plugin and Windows startup.

Protocol references and credits are preserved in the [bridge documentation](https://github.com/FallenG101/aula-f75-openrgb-wireless/blob/024c1182d3b731a3684618f65e1ec0aed071d2f0/README.md).

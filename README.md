# RainMonitorInfo

Native C++ Rainmeter plugin for connected Windows displays. It combines active Windows Display Configuration paths, monitor device registry EDID, selected DisplayID blocks, and Windows display APIs. No external process, WMI query, or PowerShell is used at runtime.

**Version 1.0.0.** The automated parser and classification tests pass on Windows x86 and x64. Rainmeter 5.0 x64 loaded the plugin and ran the test skin's update action. An x86 Rainmeter runtime test and hardware tests for configurations such as HDR and monitor hot-plug remain outstanding.

## Downloads

- [RMSKIN package](RainMonitorInfo.rmskin) includes the test skin, icons, and both plugin architectures.
- [Release downloads](https://github.com/ikarus121969/RainMonitorInfo/releases/tag/v1.0.0) include the unsigned plugin-only Windows setup and both DLLs for manual installation.

The plugin-only setup asks you to select your Rainmeter executable, detects its architecture, and installs the matching DLL. It supports the standard per-user settings directory and portable installations with a Rainmeter.ini beside Rainmeter.exe. Close Rainmeter before installing. Setup backs up an existing plugin DLL before replacing it.

## Build and installation

Requirements: Windows 10/11, Visual Studio with Desktop development with C++, a Windows SDK, x86/x64 tools, CMake 3.20+, Python 3, and Rainmeter 4.5 or later for runtime testing. Choose the DLL architecture matching Rainmeter.

From the project directory, in PowerShell:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Build.ps1
```

Visual Studio 2022 is the default generator. Specify `-Generator 'Visual Studio 18 2026'` with CMake 4.2 or later for Visual Studio 2026. After building both DLLs, run `.\installer\Build-Installer.ps1` to build the plugin-only setup.

This builds both DLL architectures in Release mode, runs the core tests on each, copies the skin and DLLs into `dist`, and assembles `dist/RainMonitorInfo.rmskin`. The packaging script checks PE machine types and exports. The generated package still needs a practical test with Rainmeter SkinInstaller; Rainmeter's official Skin Packager is the fallback if it rejects the custom footer. Use `-SkipPackage` to build without packaging. The PowerShell script does not install anything or modify your Rainmeter installation.

Manual installation: copy `dist/Skins/RainMonitorInfo` into your configured Rainmeter Skins directory and the correct `dist/Plugins/32bit/RainMonitorInfo.dll` or `dist/Plugins/64bit/RainMonitorInfo.dll` into Rainmeter's user Plugins directory (normally `%APPDATA%\Rainmeter\Plugins`). Unload Rainmeter before replacing a DLL already in use. Start Rainmeter, refresh the skin list, and load `RainMonitorInfo\Test.ini`.

A GitHub Actions workflow (`.github/workflows/build.yml`) builds both architectures and uploads the DLLs, RMSKIN package, and setup as an artifact. Trigger it manually from Actions or by pushing to `main` or `master`.

## Quick start

```ini
[MeasureDisplay]
Measure=Plugin
Plugin=RainMonitorInfo

[MeasureDiagonal]
Measure=Plugin
Plugin=RainMonitorInfo
Monitor=0
InfoType=DiagonalInch
Decimals=1

[MeasureIconID]
Measure=Plugin
Plugin=RainMonitorInfo
Monitor=1
InfoType=DisplayTypeID

[MeterDisplay]
Meter=String
MeasureName=MeasureDisplay
Text=%1

[MeterDiagonal]
Meter=String
MeasureName=MeasureDiagonal
NumOfDecimals=1
Text=%1 inches

[MeterIcon]
Meter=Image
ImageName=#@#Icons\[MeasureIconID:0].png
W=64
H=64
DynamicVariables=1
```

## Options

| Option | Default | Description |
|---|---|---|
| `Monitor` | `1` | 0 = primary; 1 and up = active display targets, primary first, then sorted by GDI source name and device path. Indexes are not guaranteed to match Windows' Identify numbers; reconnecting may change them. Cloned outputs can be separate targets. |
| `InfoType` | `DisplayType` | Case-insensitive property name. Empty value also defaults to DisplayType. |
| `Decimals` | `2` | Numeric rounding, 0–12 decimal places. For displayed trailing zeroes, set the Rainmeter String meter's `NumOfDecimals` separately. |

Text values use `GetString`, numeric values use `Update` and return null from `GetString` so Rainmeter can format the numbers. `DisplayType` and `ConnectionType` additionally return the corresponding numerical ID from `Update`. Other text properties have numerical value -1. Missing values are `Unknown` for text and -1 for numerical values, except missing display type = `Unknown Display` / 0. For position coordinates, -1 may also be a valid coordinate. `MonitorCount` is independent of `Monitor`; a failed enumeration currently yields zero active targets. All returned strings are English.

## InfoType reference

| InfoType | Return type / units | Notes |
|---|---|---|
| Name | String | Windows friendly name or EDID descriptor |
| Manufacturer | String | Common PNP IDs translated; unmapped codes returned unchanged |
| ManufacturerID | String | Three-letter EDID PNP ID |
| ProductID | String | Four-digit uppercase hexadecimal EDID code |
| SerialNumber | String | EDID serial descriptor or unsigned numeric serial as text |
| ManufactureYear | Number | EDID manufacturing year; not model year |
| ManufactureWeek | Number | EDID week, 1–53 |
| DevicePath | String | Windows monitor interface path |
| MonitorCount | Number | Active targets, independent of selected monitor |
| PhysicalWidth | Number, cm | DisplayID/EDID viewable image width |
| PhysicalHeight | Number, cm | DisplayID/EDID viewable image height |
| DiagonalCM | Number, cm | Derived from physical dimensions |
| DiagonalInch | Number, inch | Derived from physical dimensions |
| PPI | Number | Native pixel diagonal divided by physical diagonal |
| AspectRatio | String | Current resolution mapped to closest common ratio within 6%, otherwise exact |
| AspectRatioExact | String | Current pixel dimensions reduced by GCD |
| DisplayType | String + ID | Plugin classification, see below |
| DisplayTypeID | Number | Plugin classification ID |
| Resolution | String | Current source desktop resolution, e.g. 3440x1440 |
| ResolutionWidth | Number, px | Current source width |
| ResolutionHeight | Number, px | Current source height |
| NativeResolution | String | Explicit DisplayID native pixel format or Windows preferred mode / EDID first detailed timing fallback |
| NativeResolutionWidth | Number, px | Same source as NativeResolution |
| NativeResolutionHeight | Number, px | Same source as NativeResolution |
| RefreshRate | Number, Hz | Windows target path nominal refresh; may differ from instantaneous VRR rate |
| MaxRefreshRate | Number, Hz | Maximum driver-enumerated frequency at the current source resolution, not absolute panel capability |
| ColorDepth | Number, bits/channel | Active Windows output bits/channel when exposed |
| HDRSupported | Number, 0/1 | Windows Advanced Color Info 2 or EDID CTA PQ/HLG information |
| HDREnabled | Number, 0/1 | Windows 11 advanced color mode; older API only resolves known-off cases, otherwise -1 |
| Orientation | String | Landscape / Portrait based on current source dimensions |
| Rotation | Number, degrees | Windows target rotation (0/90/180/270) |
| Scaling | Number, % | Effective DPI / 96, subject to Rainmeter process DPI awareness |
| ConnectionType | String + ID | Windows output technology name |
| ConnectionTypeID | Number | Windows DISPLAYCONFIG_VIDEO_OUTPUT_TECHNOLOGY, Other = -1 |
| IsPrimary | Number, 0/1 | Windows primary desktop source (clones may share it) |
| IsInternal | Number, 0/1 | Internal output technology heuristic |
| IsActive | Number, 0/1 | Active targets are 1; inactive targets are not enumerated |
| IsVirtual | Number, 0/1 | Explicit indirect-virtual output flag; other virtual drivers may not be marked |
| PositionX | Number, px | Desktop source X, may be negative |
| PositionY | Number, px | Desktop source Y, may be negative |
| WorkAreaWidth | Number, px | Windows work area, DPI-context dependent |
| WorkAreaHeight | Number, px | Windows work area, DPI-context dependent |
| EDIDVersion | String | EDID base-block version |

## Display classification and icons

| ID | Name | Rule (priority order below) |
|---:|---|---|
| 0 | Unknown Display | No valid classification |
| 1 | Standard Monitor | Native landscape ratio below 1.5 |
| 2 | Widescreen Monitor | Native landscape ratio 1.5 to <2 |
| 3 | Ultrawide Monitor | Native landscape ratio 2 to <3 |
| 4 | Super Ultrawide Monitor | Native landscape ratio >=3 |
| 5 | Portrait Monitor | Current source is portrait |
| 6 | Internal Display | Internal connection technology |
| 7 | Television | Explicit DisplayID TV product/use-case designation |
| 8 | Projector | Explicit DisplayID 1.x projection operating mode |
| 9 | Virtual Display | Explicit indirect virtual connection |

Priority: virtual, internal, projection, TV, portrait, then native aspect ratio (current resolution if native is unavailable). These IDs are **not a VESA standard**. TV/projector identification is only possible when the appropriate DisplayID information is reported; other TVs/projectors may fall into monitor categories. Miracast is not automatically virtual. The icon set contains ten original 256x256 RGBA PNGs with transparent backgrounds (`0.png` through `9.png`). Editable SVG masters and a contact sheet are in `docs`. They use a matching silver/anthracite/blue technical palette, not the exact earlier AI-generated SMBIOS artwork.

## Native Rainmeter behavior

```ini
[Rainmeter]
Update=1000

[MeasureType]
Measure=Plugin
Plugin=RainMonitorInfo
Monitor=1
UpdateDivider=5
Disabled=0
OnUpdateAction=[!Log "Monitor measure updated" "Notice"]
OnChangeAction=[!Log "Monitor type changed: [MeasureType]" "Notice"]
```

Rainmeter owns `UpdateDivider`, `Disabled`, `OnUpdateAction`, `OnChangeAction`, conditional actions, substitutions, pausing, dynamic option reload, and the measure-control bangs. The plugin implements the standard lifecycle and does not execute these actions itself. `Update()` collects/looks up a value and saves a per-measure snapshot; `GetString()` returns that snapshot without refreshing. A thread-safe shared cache is reused for 750 ms. Hot-plug changes are detected on subsequent permitted updates, not through an always-running background thread. Manual update does not bypass the cache interval. `Disabled=1` and `UpdateDivider=-1` do not make a measure observe another instance's changes. Exact first-update/action semantics are Rainmeter's responsibility.

## Test skin and manual acceptance tests

Open the Rainmeter log. The Test skin displays every InfoType and has controls for primary/monitor 1/monitor 2, disable/enable, and manual update. It logs text and numerical changes separately. The `UpdateDivider=-1` measure can be manually updated. To test more than two monitors, edit `MonitorIndex` or add selection buttons. To verify text and numeric change actions when monitors share a type, temporarily change the InfoType with `!SetOption` or attach/remove a display. Use different InfoType values and `DynamicVariables=1` to exercise option reload. Test disconnect/reconnect, clone mode, portrait, HDR, and negative desktop coordinates on actual hardware. Validate that the disabled measure does not update while others do. See [the test results](docs/TestResults.txt) for the checks completed so far.

## Portable tests

```sh
cmake -S . -B core-build -DRAINMONITORINFO_CORE_TESTS_ONLY=ON
cmake --build core-build
ctest --test-dir core-build --output-on-failure
```

These test parser and classification logic with synthetic data; they do not prove Windows API correctness or plugin ABI runtime compatibility.

## Limitations

Only active display paths are enumerated. EDID is read from the matching Windows monitor interface registry key; missing/overridden EDID, remote sessions, specialized drivers, and disconnected outputs can limit data. DisplayID support is deliberately partial: EDID-contained 1.x/2.x image size, native pixel format and explicit TV/projection classification. Standalone DisplayID and all optional feature blocks are not fully decoded. HDR on older Windows, manufacturer names, preferred versus physical native resolution, and DPI can be incomplete. No device database is shipped. The plugin does not change Windows settings.

## References

- Rainmeter SDK: https://github.com/rainmeter/rainmeter-plugin-sdk
- Rainmeter native plugin implementation: https://github.com/rainmeter/rainmeter/blob/master/Library/MeasurePlugin.cpp
- Microsoft QueryDisplayConfig: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-querydisplayconfig
- Microsoft display device information: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ne-wingdi-displayconfig_device_info_type
- Microsoft display descriptor guidelines: https://learn.microsoft.com/en-us/windows-hardware/design/component-guidelines/display/
- DisplayID field reference: https://sources.debian.org/src/edid-decode/0.1~git20220315.cb74358c2896-1/parse-displayid-block.cpp
- Rainmeter packaging: https://docs.rainmeter.net/manual/publishing-skins/

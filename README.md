# USBTrace

A Windows USB protocol analyzer that captures and decodes USB traffic at the kernel level. USBTrace consists of a kernel-mode filter driver, a GUI application for real-time capture and analysis, and a set of decoder plug-ins for major USB device classes.

## Features

- Real-time USB packet capture via kernel-mode filter driver
- Per-device and per-class filtering
- Trigger-based capture (start/stop on matching patterns)
- Non-stop (circular buffer) capture mode
- Configurable capture buffer size (up to 4500 MB)
- Decoded view of USB requests, URBs, and data payloads
- USB device tree view with descriptor details
- Search within captured log data
- Export to HTML or native `.utl` log files
- Performance statistics view
- Supports x86 and x64 Windows

## Supported USB Device Classes

| Decoder | Class |
|---------|-------|
| HIDDecoder | Human Interface Device (HID) |
| HubDecoder | USB Hub |
| MSDDecoder | Mass Storage (Bulk-Only & CBI) |
| AudDecoder | Audio |
| CDCDecoder | Communications Device Class (CDC) |
| CCIDDecoder | Chip/Smart Card (CCID) |
| VidDecoder | Video |
| SICDecoder | Smart Card Interface Class |
| PHDCDecoder | Personal Healthcare Device Class |
| PrinterDecoder | Printer |
| TMCDecoder | Test & Measurement Class (USBTMC) |
| WCDecoder | Wireless / Bluetooth (BTDecoder + HWADecoder) |
| VendorDecoder | Vendor-specific fallback |

## Architecture

```
┌──────────────────────────────┐
│     USBTrace.exe (GUI)       │  MFC Document/View application
│   CMainFrame / CUSBTraceDoc  │
└────────────┬─────────────────┘
             │  IOCTL
┌────────────▼─────────────────┐
│    utdrv.sys (kernel driver) │  WDM filter driver — hooks USB stack
└──────────────────────────────┘
             │  per-packet data
┌────────────▼─────────────────┐
│   Decoder DLLs (plug-ins)    │  One DLL per USB device class
└──────────────────────────────┘
```

The GUI reads raw USB packets captured by `utdrv.sys` and passes them to the appropriate decoder DLL based on the USB class of the device. Decoded results are displayed in a list view with expandable detail panes.

## Requirements

### To run
- Windows 2000 or later (x86 or x64)
- Administrative privileges (required to load the kernel driver)
- The `utdrv.sys` driver and all decoder DLLs must be in the same directory as `USBTrace.exe`

### To build
- **Visual Studio 2012** (toolset v110 / v110_xp)
- **Windows 7 DDK** (WDK 7600.16385.1) installed at `D:\WINDDK\7600.16385.1\`
  - The driver project (`utdrv`) uses the DDK build system
  - If your DDK is installed elsewhere, update the include/library paths in `utdrv\sources` and the project property sheets

## Building

Open `USBTrace\USBTrace.sln` in Visual Studio 2012. The solution contains the main application and all decoder DLL projects.

**Win32 Release:**
```
msbuild USBTrace\USBTrace.sln /p:Configuration=Release /p:Platform=Win32
```

**x64 Release:**
```
msbuild USBTrace\USBTrace.sln /p:Configuration=Release /p:Platform=x64
```

**Kernel driver (`utdrv`)** must be built separately using the DDK build environment:
```
cd utdrv
build -cZ
```
Or open a WDK build command prompt and run `build` in the `utdrv` directory for the target architecture.

## Project Structure

```
USBTrace/          Main GUI application (MFC)
utdrv/             Kernel-mode filter driver (WDM/WDK)
HIDDecoder/        HID class decoder DLL
HubDecoder/        Hub class decoder DLL
MSDDecoder/        Mass Storage decoder DLL
AudDecoder/        Audio class decoder DLL
CDCDecoder/        CDC decoder DLL
CCIDDecoder/       CCID decoder DLL
VidDecoder/        Video decoder DLL
SICDecoder/        Smart Card Interface decoder DLL
PHDCDecoder/       PHDC decoder DLL
PrinterDecoder/    Printer class decoder DLL
TMCDecoder/        USBTMC decoder DLL
WCDecoder/         Wireless/BT decoder DLL (contains BTDecoder and HWADecoder)
VendorDecoder/     Vendor-specific fallback decoder DLL
```

## Third-Party Components

The following third-party code is included in the `USBTrace/` source tree:

| Component | Author | License |
|-----------|--------|---------|
| `HLinkCtrl/` — Hyperlink control | PJ Naughter | Permissive (attribution required) |
| `CPPToolTip/` — Tooltip with HTML rendering | Eugene Pustovoyt | Free for OSS/freeware use |
| `Graph/2DPushGraph.*` — Push graph control | Stuart Konen | No explicit license |
| `HexEdit/` — Hex editor control | Various | See individual file headers |
| `smtp/` — SMTP client | PJ Naughter | See file header |
| `inc/usb.ids.txt` — USB vendor/device ID database | Linux USB Project | GPL |

## License

This project is released under the **GNU General Public License v2 (or later)**. See `LICENSE` for details.

The USB ID database (`USBTrace/inc/usb.ids.txt`) is from the [Linux USB project](http://www.linux-usb.org/usb-ids.html) and is also GPL-licensed.

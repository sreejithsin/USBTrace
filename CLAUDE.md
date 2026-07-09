# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

**USBTrace** is a professional USB protocol analysis and monitoring suite for Windows, built with C/C++ and MFC. It captures and decodes USB traffic at the kernel level and presents decoded data in a GUI application.

## Build System

- **IDE:** Microsoft Visual Studio 2012 (toolset v110 / v110_xp for XP support)
- **Main solution:** `USBTrace\USBTrace.sln` (15 projects)
- **Driver (utdrv):** Requires Windows 7 DDK installed at `D:\WINDDK\7600.16385.1\`
- **Platforms:** Win32 (x86), x64; configurations: Debug, Release, Checked, Free

Build from Visual Studio or MSBuild:
```
msbuild USBTrace\USBTrace.sln /p:Configuration=Release /p:Platform=Win32
msbuild USBTrace\USBTrace.sln /p:Configuration=Debug /p:Platform=x64
```

Each decoder DLL can be built independently via its own `.sln` file in the respective directory.

## Architecture

The system has three layers:

### 1. Kernel Driver (`utdrv/`)
- Entry point: `Init.c` → `DriverEntry()`
- Hooks into the USB stack via WDM filter driver techniques
- Communicates with user-mode via IOCTLs (`utdrv_dispatchControl`)
- Uses spinlocks around `GLOBAL_STORAGE globalStorage` for thread safety

### 2. Main GUI Application (`USBTrace/`)
- Standard MFC Document/View architecture
  - App: `CUSBTraceApp` (USBTrace.cpp)
  - Frame: `CMainFrame` (MainFrm.h/cpp) with dockable panes
  - Document: `CUSBTraceDoc` (USBTraceDoc.h/cpp)
  - View: `CUSBTraceView` (USBTraceView.h/cpp)
- Reads trace data captured by `utdrv` and hands raw packets to decoder plugins
- Registry settings stored under key `"SysNucleus"`

### 3. Decoder Plugins (DLLs)
Each USB device class has its own decoder DLL loaded at runtime:

| Directory | Class |
|-----------|-------|
| `HIDDecoder/` | Human Interface Device |
| `HubDecoder/` | USB Hub |
| `MSDDecoder/` | Mass Storage |
| `AudDecoder/` | Audio |
| `CDCDecoder/` | Communications (CDC) |
| `CCIDDecoder/` | Chip/Smart Card (CCID) |
| `VidDecoder/` | Video |
| `SICDecoder/` | Smart Card Interface |
| `PHDCDecoder/` | Personal Healthcare |
| `PrinterDecoder/` | Printer |
| `TMCDecoder/` | Test & Measurement |
| `WCDecoder/` | Wireless/Bluetooth (BTDecoder + HWADecoder) |
| `VendorDecoder/` | Vendor-specific fallback |

Each decoder follows the pattern: `C[Class]DecoderApp : public CWinAppEx` with exports defined in a `.def` file.

### Supporting Utilities
- `LogConvertingTool/` — Converts/processes captured log files (`CLogConverter`)
- `RegCodeGenerator/` — MFC dialog app for generating registration codes

## Testing

Test suite is a console application (not a standard framework):
- Location: `Testing/UT_TestSuite/`
- Main driver: `UT_TestSuite.cpp`
- USB IOCTL tests: `usbioctltest.cpp`
- Additional test dirs: `Testing/HCD/`, `Testing/USBD/`, `Testing/VendorClassDecoding/`

Run by building and executing the `UT_TestSuite` console binary directly.

## Key Headers & Shared Definitions

- `inc/usbiodef.h` — Shared IOCTL and data structure definitions used across driver and user-mode
- `inc/usb.ids.txt` — USB vendor/device ID database
- Each component uses `stdafx.h` precompiled headers

## Code Conventions

- **Warning level W3** across all projects; SAL annotations (`sal.h`) are force-included
- Static MFC linking (not DLL)
- Precompiled headers via `stdafx.h`/`stdafx.cpp` in every component
- Architecture-specific preprocessor: `WIN32`, `_WIN64`, `_IA64_` as appropriate
- Debug builds: optimization disabled; Release: `MaxSpeed` + `OnlyExplicitInline` + string pooling

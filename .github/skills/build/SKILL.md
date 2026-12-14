---
name: build
description: Build, compile, or rebuild the WinUI candidate and run its tests.
---

# Building WinUI

Run the commands from Visual Studio Developer PowerShell at the repository root.

```powershell
$configuration = 'Debug' # Use DebugFinal to verify Final.
$props = @('/p:Platform=x64', "/p:Configuration=$configuration")
msbuild WinUI.slnx /restore /m:2 @props
msbuild eng\ci\WinUI.proj /t:Test @props
```

Use `src/runtime/Microsoft.UI.Xaml.vcxproj` for a targeted runtime build. Build the solution before running the complete test suite. The runtime, metadata and projection projects also support Win32 and ARM64.

The build and test guide describes packaging, compatibility comparison and deployment. [WinUI build and test guide](../../../docs/design-notes/m3-5.md)

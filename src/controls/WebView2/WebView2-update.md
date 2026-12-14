# Updating the WebView2 SDK

Set `WinUIWebView2Version` in `Directory.Packages.props`. The native build uses the same Windows metadata and SDK version that `PackComponent` records in the NuGet dependency.

Build Preview and Final through `WinUI.slnx` and run `eng/ci/WinUI.proj /t:Test` after changing the version. The retired runtime-installer update belonged to the old TAEF test payload.

# Win32 XAML Islands sample

Select `WinUICppIslands` as the startup project in `WinUI.slnx` and use an x64 configuration. Build and launch with F5. The project compiles `IslandCard.xaml` and stages the local runtime and its dependencies next to the executable. Startup checks the loaded DLL and the compiled card resource.

The sample covers the multi-island hosting scenario from WinUICppIslandsSampleApp.

- **Add island** creates a new `DesktopWindowXamlSource` on the same dispatcher thread. Each card has independent input state. Successive cards alternate between left-to-right and right-to-left layout.
- Edit the message, choose an item and select **Show message** to open a native modal dialog.
- Use Tab and Shift+Tab to move between native buttons and XAML content. Resize the window to rearrange the child site bridges.
- **Close this island** posts a request to the native window so teardown runs after the XAML click handler returns. **Clear all** removes all sources and leaves the host ready to create more.

The host revokes focus handlers and closes every source before shutting down the XAML manager and dispatcher queue. The sample and performance runner reuse the existing platform activation manifest from `src/samples/Candidate` as a read-only build input.

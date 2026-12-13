# WinUI WinDbg extension

Build `WinUI.DbgExt.vcxproj` with the x64 MSVC host tools and the Windows SDK selected by `eng/build`. The project imports `Native.Default.props`, `Native.props` and `Native.Code.props`. It uses the SDK's DbgEng and debugger data model COM interfaces, the Windows resource compiler and the shared C++ runtime. It has no build dependency on a WinUI DLL, generated projections, an external JavaScript package or a debugger installation.

In the `/Tools/` folder of `WinUI.slnx`, map all solution platforms to the debugger host architecture.

```xml
<Project Path="src/tools/dbgext/WinUI.DbgExt.vcxproj">
  <Platform Project="x64" />
</Project>
```

## Loading

Use x64 WinDbg with the debugger data model, an application stopped in the debugger or a dump containing the native heap, and the matching **private PDB** for `Microsoft.UI.Xaml.dll` or `WinUI.Candidate.dll`. The normal DLL path is `$(WinUIHostBin)WinUI.DbgExt\WinUIDbgExt.dll`. With the default Debug output root, load it as follows, substituting the absolute checkout path.

```text
.load <repo>\artifacts\winui\x64\Debug\bin\WinUI.DbgExt\WinUIDbgExt.dll
!WinUIDbgExt.xamltools
!xamlthreads
!xamlclass 540
!xamlsploredumper true
```

Use the qualified form `!WinUIDbgExt.command` if another extension handles the same alias. Addresses are hexadecimal. Counts and XBF IDs are decimal and also accept a `0x` prefix. No command calls the target, changes the current thread or writes target memory.

## Commands

| Command | Data source and output |
| --- | --- |
| `!xamlthreads` | Groups live `Graph::owners` records by the owning thread. Shows attached visual roots, detached visual counts and the current thread marker. |
| `!xamlelement <address>` | Accepts an implementation or tracker owner pointer, or a native interface pointer with MSVC RTTI. Shows tracker counters, bounds, parent, children, stored DP layers and event tokens. |
| `!xamlclass [id]` | Lists generated factories, or looks up an XBF type ID and the property descriptors for that owner. Zero can match multiple types with no stable XBF number. |
| `!xamlclass -1` | Lists dynamically registered property owners and descriptors. |
| `!xamlclrobj <address>` | Finds managed tracker edges by native owner, lifetime or `IReferenceTrackerTarget` address. Use the matching SOS and CLR DAC for an arbitrary GC heap object. |
| `!xamltriage [count]` | Reports the last exception event, decoded SE01/SE02 records, module versions and the current debugger stack. |
| `!xamlstowed [count]` | Shows saved stacks for a stowed exception event. Falls back to current-thread COM error info. The default is 64 records, capped at 256. |
| `!xamltools [versions\|stack\|error]` | Shows help, module versions, a filtered stack or the COM TLS error. Thread errors require symbols for ntdll and combase. |
| `!xamlsploredumper [true] [root]` | Prints the tree followed by a JSON snapshot. Pass `true` for JSON alone. |
| `!xamlsplore [root]` | Writes a new self-contained HTML file in the debugger host's temporary directory and prints its path. Open it locally to filter elements and properties or select layout rectangles. |

## Interpreting snapshots

The extension reads MSVC STL layouts from the target PDB. A stopped process can be midway through a collection update. Missing pages, unavailable types and inconsistent links can produce an incomplete snapshot. The commands bound their traversals, report incomplete records and honor debugger interrupts.

The tree follows `UIElement::association` through the shared visibility state of `Lifetime` and `Weak`. It includes all attached roots by default. Supplying a root also permits inspection of detached subtrees. Siblings appear in address order. The viewer accumulates layout offsets without applying composition transforms, clips or z-order. C++/WinRT reference boxes expose their scalar, enum, string or structured value when its PDB layout and memory are available. Other entries identify the boxed object or managed target. Inherited, style, template, local, animation and coercion sources remain distinguishable. Default providers and getters are never invoked.

The new runtime does not keep the old DXamlCore TLS instance, mutable class-index table or private stowed-error list. The command names are preserved, while the native extension reports the tracker graph, XBF metadata and operating-system exception records. It does not install the old JavaScript model visualizers. Snapshots contain process data and addresses. Handle them like dumps.

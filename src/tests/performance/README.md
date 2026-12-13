# WinUI performance workloads

Build `WinUI.Performance` in `WinUI.slnx` on x64. A normal build compiles the XAML and stages the candidate runtime, its registration manifest and the local dependencies. Measurement is opt-in and needs an interactive Windows desktop.

From the repository root, use a Visual Studio developer command prompt. For example, measure ten fresh processes for the button grid.

```bat
msbuild src\tests\performance\WinUI.Performance.vcxproj -restore -t:MeasureMUX -p:Configuration=Release -p:Platform=x64 -p:PerfScenario=ButtonApp -p:LaunchCount=10
```

Use the same project and select one target per invocation. Omit `PerfScenario` to run the entire selection. A scenario name is the XAML file name without its extension.

| Target | Workloads |
| --- | --- |
| `MeasureMUX` | MinApp, ButtonApp, TextBlockApp, HelloWorldApp, NavApp and all seven Islands workloads |
| `MeasureIslands` | BlankUserControl, ButtonUserControl, CommandBarUserControl, ExampleUserControl, ListViewUserControl, TextBoxUserControl, TreeViewUserControl |
| `MeasureScrolling` | VerticalItemsRepeater, HorizontalItemsRepeater, VerticalListView, HorizontalListView, GridView |
| `RunPGOInputs` | SimpleIslandApp, HelloWorldPGO, CommonControlsPGO |
| `Measure` | All 20 workloads |

## Results

The default output is `$(WinUIOutput)results\performance\<scenario>.csv`. Use separate `PerfResults` directories to retain successive runs. A successful run replaces its scenario CSV after the final iteration. On failure the command returns an error and leaves the partial results under a process-specific name. An earlier complete CSV may still exist.

Each iteration starts a new worker with a 1280 by 800 client area. The driver uses the system performance counter across processes and prints the median and nearest-rank p95 for readiness. There is no warm-up or OS cache reset. Keep the machine, power policy, DPI, channel and configuration fixed for comparisons. Both Release and ReleaseFinal are supported. Debug and DebugFinal are useful for diagnostics.

| CSV field | Definition |
| --- | --- |
| `ready_ms` | Time from immediately before process creation until a connected XAML Island has a loaded root with a nonzero layout size. This measures layout readiness. Display presentation can occur later. |
| `lifecycle_ms` | Time from the same start to child process exit, including checks, optional scrolling and shutdown |
| `cpu_ms` | User and kernel CPU time of the worker process |
| `workload_ms` | Time spent in the scrolling sequence, zero for startup workloads |
| `peak_working_set_bytes` | Peak process working set through the end of the workload |
| `private_bytes` | Private committed bytes sampled before teardown |

`LaunchCount` defaults to 1. `PerfTimeoutMs` defaults to 3000 in Release configurations and 30000 in Debug configurations. `PerfScrollTimeoutMs` defaults to 120000. A timeout, failed activation, missing scenario resource, invalid grid shape or missing scroll movement fails the measurement.

## Scope

The native runner reuses the XAML layouts from the original MUX applications with a common unpackaged desktop host. ButtonApp has 225 buttons. TextBlockApp uses 225 canvases with five text blocks each. The original managed NavApp layout runs in the native host. The results are specific to the local runtime and host. Packaged application activation, CLR startup, WUX baselines and ETW trace analysis have separate measurement boundaries.

The scrolling templates bind to the 1,994 records in `Sightings.tsv` by field index. Each worker updates the first count three times, then scrolls five item lengths and ten pages in each direction from both ends. It uses synchronous `ChangeView` and layout updates. This isolates layout and scrolling work from hardware input injection, device-specific gestures and deliberate delays.

The PGO target exercises the three application inputs on the selected runtime. Instrumentation, profile collection and merging belong to the profiling build. The desktop host supplies the application window, and the CommonControls input places the home page directly in its frame.

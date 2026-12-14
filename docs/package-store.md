# Local package feed

`artifacts/package-store/` is the local NuGet feed configured by the root `NuGet.config`. Create the directory before restoring a project from this feed.

Use `PackComponent` for candidate WinUI packages. Its output is under `$(WinUIRoot)<arch>/<Configuration>/packages/component/`. Copy a candidate `.nupkg` to the local feed when testing it in a standalone sample.

After building `WinUI.slnx`, run `eng\packaging\pack.component.cmd /version 3.0.0-dev` from a Visual Studio developer prompt to pack directly into the local feed. The command uses `Configuration` and `BuildPlatform` from the current environment and defaults to `Debug|x64`.

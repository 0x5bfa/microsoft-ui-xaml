# Local package feed

`artifacts/package-store/` is the local NuGet feed configured by the root `NuGet.config`. Create the directory before restoring a project from this feed.

Use `PackComponent` for candidate WinUI packages. Its output is under `$(WinUIRoot)<arch>/<Configuration>/packages/component/`. Copy a candidate `.nupkg` to the local feed when testing it in a standalone sample.

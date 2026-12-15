# Source code structure

## Table of Contents

- [/build, /tools](#build-tools)
- [/src/runtime](#srcruntime)
- [/docs](#docs)
- [/dxaml](#dxaml)
- [/eng](#eng)
- [/Helix](#helix)
- [/src](#src)

## /build, /tools
These folders contain scripts and other support machinery that you shouldn't 
need to edit for most changes.

In particular: /build/NuSpecs enables .nupkg generation

## /src/runtime

The WinUI runtime implementation is grouped by XAML namespace. Each control folder keeps its native implementation, control-specific event arguments, IDL, styles, and test assets together where applicable. Event arguments shared by multiple controls stay with their declaring namespace. The lifetime and WinRT infrastructure live in the lowercase lifetime and winrt folders.

Controls, control primitives, and Tabular controls have their own namespace folders. The layout organizes source files for the unified runtime project.

## /docs
This is where the repo documentation lives, including this document.

Note that developer usage documentation can be found separately on docs.microsoft.com.

## /dxaml
This is where the majority of WinUI source code is. This contains all the test and source code
for Microsoft.UI.Xaml.dll and Microsoft.UI.Xaml.Phone.dll.

## /eng
All build system and other engineering related files go in this directory.
For more information on the build system, see the [build system design](building/build-system-design.md)

## /Helix
This folder contains scripts as it pertains to running tests in Helix. You shouldn't
need to edit these for most changes, unless you are doing test infrastructure work.

## /src
The [XAML compiler](../src/tools/xamlcompiler/) lives under `src/tools/`, together with its MSBuild tasks, tests, and the command-line project used by `WinUI.slnx`.

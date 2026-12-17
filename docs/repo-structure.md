# Source code structure

## Table of Contents

- [/build, /tools](#build-tools)
- [/src/xaml](#srcxaml)
- [/src/core](#srccore)
- [/docs](#docs)
- [/dxaml](#dxaml)
- [/eng](#eng)
- [/samples](#samples)
- [/tests](#tests)
- [/Helix](#helix)
- [/tools](#tools)

## /build, /tools
These folders contain scripts and other support machinery that you shouldn't 
need to edit for most changes.

In particular: /build/NuSpecs enables .nupkg generation

## /src/xaml

XAML type implementations are grouped by namespace. Each control folder keeps its native implementation, control-specific event arguments, IDL, styles, and test assets together where applicable. Event arguments shared by multiple controls stay with their declaring namespace. The native project also contains the WinRT activation entry point and the XAML host.

## /src/core

The reference tracker, dependency property value store, drawing device, and tracing are shared by the XAML implementation. Core may use Windows and Windows App SDK primitives. Its headers and sources are independent of the XAML implementation and its generated types. The native project compiles both directories into the same DLL.

## /docs
This is where the repo documentation lives, including this document.

Note that developer usage documentation can be found separately on docs.microsoft.com.

## /dxaml
This is where the majority of WinUI source code is. This contains all the test and source code
for Microsoft.UI.Xaml.dll and Microsoft.UI.Xaml.Phone.dll.

## /eng
All build system and other engineering related files go in this directory.
For more information on the build system, see the [build system design](building/build-system-design.md)

The WinRT metadata and language projections live in [eng/projection](../eng/projection/).

## /samples

Sample apps and usage examples live in this directory.

## /tests

This directory contains runtime, compatibility, compiler, and performance tests.

## /Helix
This folder contains scripts as it pertains to running tests in Helix. You shouldn't
need to edit these for most changes, unless you are doing test infrastructure work.

## /tools
The [XAML compiler](../tools/xamlcompiler/) lives under `tools/`, together with its MSBuild tasks and the command-line project used by `WinUI.slnx`.

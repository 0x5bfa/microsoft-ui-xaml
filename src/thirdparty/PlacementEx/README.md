# PlacementEx

The Microsoft PlacementEx headers come from
`microsoft/microsoft-ui-xaml` commit `cd3c1db8eb81c0d306ac442e05edc1ea0c3c2177`.
The headers retain their original copyright
notices and are distributed under the [MIT license](LICENSE).

`WindowPlacement.cpp` defines `WINUI_PLACEMENTEX` and
`WINUI_PLACEMENTEX_LIGHTUP` and includes the four headers in dependency order.
This configuration uses monitor fitting and dynamic lookup of
`ApplyWindowAction`. It excludes the registry helpers, monitor topology cache,
string serialization and virtual desktop APIs.

See [Remembering Window Positions](RememberingWindowPositions.md) for the placement guidance and [Win32 Concepts](Win32Concepts.md) for native window behavior.

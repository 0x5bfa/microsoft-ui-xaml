# XAML Compiler Unit Tests

`src\tests\xamlcompiler\runtests.cmd` runs the XamlCompiler unit tests produced by the
current WinUI build environment.

## Quick start

From the repository root in a Visual Studio Developer Command Prompt, build
and run the x64 Preview tests.

```cmd
set Configuration=Debug
msbuild src\tests\xamlcompiler\Tests\UnitTests\XamlCompilerUnitTests.csproj /restore /p:Configuration=%Configuration% /p:Platform=x64
src\tests\xamlcompiler\runtests.cmd
```

Set `Configuration=DebugFinal` and repeat the build and run for Final. Run the
two configurations sequentially because some cases use the same temporary
project directory. The unit-test project builds the current command-line
compiler and the managed test fixtures before staging the test payload.

## Usage

```cmd
src\tests\xamlcompiler\runtests.cmd [vstest arguments]
```

All arguments are forwarded unchanged to `vstest.console.exe`.

Examples:

```cmd
src\tests\xamlcompiler\runtests.cmd
src\tests\xamlcompiler\runtests.cmd /Tests:TestProxies
src\tests\xamlcompiler\runtests.cmd /TestCaseFilter:"FullyQualifiedName~Basic01"
src\tests\xamlcompiler\runtests.cmd "/Logger:trx;LogFileName=XamlCompilerTests.trx"
```

The runner uses the x64 payload for `%Configuration%`, defaulting to `Debug`.

## Test payload

The script runs `UnitTests.dll` directly from the build output.

```text
%WinUIRoot%\x64\%Configuration%\bin\XamlCompilerUnitTests
```

`WinUIRoot` defaults to `artifacts\winui` in the repository. To use a different
absolute path, set `WinUIRoot` with a trailing backslash before building and
running the tests.

The project build places the test assembly, compiler assemblies, managed test
inputs, reference closures, codegen targets, and test masters in that directory.
Running from the build output avoids a second staging directory and stale copied
files.

The build creates `XamlCompilerUnitTests.payload.complete` only after all required
payload inputs have been validated and copied successfully. Before starting
VSTest, the script checks that marker and `UnitTests.dll`. If either is missing,
build `XamlCompilerUnitTests.csproj` for the selected configuration and retry.

## VSTest discovery

The script resolves `vstest.console.exe` without assuming a Visual Studio
version or edition. It checks, in order:

1. `VSTEST_CONSOLE`, when explicitly set.
2. The initialized `PATH`.
3. `DevEnvDir` and `VSINSTALLDIR` from the Visual Studio developer environment.
4. A version-independent `vswhere` lookup.

If VSTest cannot be found, use a Visual Studio Developer Command Prompt with
the Visual Studio Test Platform installed, or set `VSTEST_CONSOLE` explicitly.

## Test settings

The script uses `test.runsettings` from this directory. Its
`DeploymentEnabled=false` setting is required because the build output already
contains the complete dependency set next to `UnitTests.dll`; MSTest deployment
would otherwise run from a partial copied payload.

The script returns VSTest's exit code unchanged.

## Additional test inputs

Build the current C# projection, the three basic C# regression fixtures, and the
unit-test payload for the same configuration to compare their generated code.

```cmd
set Configuration=Debug
msbuild src\tests\runtime\managed\Projection.csproj /restore /p:Configuration=%Configuration% /p:Platform=x64
dotnet build src\tests\xamlcompiler\Tests\RegressionProjects\Basic\CSharp\Simple\SimpleCS.csproj -c %Configuration% -p:Platform=x64 -p:DisableXbfGeneration=true -m:1 -nr:false
dotnet build src\tests\xamlcompiler\Tests\RegressionProjects\Basic\CSharp\ConsoleExe\ConsoleExe.csproj -c %Configuration% -p:Platform=x64 -p:DisableXbfGeneration=true -m:1 -nr:false
dotnet build src\tests\xamlcompiler\Tests\RegressionProjects\Basic\CSharp\WinExeAppContainerTrue\WinExeAppContainerTrue.csproj -c %Configuration% -p:Platform=x64 -p:DisableXbfGeneration=true -m:1 -nr:false
msbuild src\tests\xamlcompiler\Tests\UnitTests\XamlCompilerUnitTests.csproj /restore /p:Configuration=%Configuration% /p:Platform=x64
src\tests\xamlcompiler\runtests.cmd /TestCaseFilter:Name~Codegen_BasicCS
```

These tests compare the C# sources from both compiler passes with the checked-in
masters. The console and AppContainer fixtures also check that desktop `Main`
retains its STA attribute. The build commands release the XAML compiler's MSBuild
task assembly when each fixture finishes so a later build can update it.
Omitting `DisableXbfGeneration` also exercises XBF generation and C#/WinRT
marshalling generation. The pinned XBF generator rejects the named string in
`SimpleCS` with `WMC0610`. The console and AppContainer fixtures emit XBF, then
fail with `CSWINRTINTEROPGEN0055` during C#/WinRT marshalling generation.
To check only their XBF and managed compilation, replace
`-p:DisableXbfGeneration=true` with `-p:CsWinRTGenerateInteropAssembly=false`.

### Native C++/WinRT fixtures

Build the three basic native fixtures with Visual Studio MSBuild. The projects
use the in-repo compiler, the current WinUI WinMDs, and the pinned C++/WinRT
package. Use the same configuration for the fixtures and the unit-test payload.

```cmd
set Configuration=Debug
set NativeFixtures=src\tests\xamlcompiler\Tests\RegressionProjects\Basic\CppWinRT
msbuild "%NativeFixtures%\Simple\SimpleCppWinRT.vcxproj" /restore /p:Configuration=%Configuration% /p:Platform=x64
msbuild "%NativeFixtures%\NoAppContainerProperty\NoAppContainerPropertyCppWinRT.vcxproj" /p:Configuration=%Configuration% /p:Platform=x64
msbuild "%NativeFixtures%\EventHandling_968976\EventHandling_968976.vcxproj" /p:Configuration=%Configuration% /p:Platform=x64
msbuild src\tests\xamlcompiler\Tests\UnitTests\XamlCompilerUnitTests.csproj /restore /p:Configuration=%Configuration% /p:Platform=x64
src\tests\xamlcompiler\runtests.cmd /TestCaseFilter:"Name=Codegen_BasicCppWinRT|Name=Codegen_BasicCppWinRTNoAppContainerProperty|Name=Codegen_EventHandlingCppWinRT"
```

Repeat with `DebugFinal`. The generated files are under
`%WinUIRoot%\x64\%Configuration%\obj\CompilerTests\Basic\CppWinRT`.
The comparison uses the shared masters and applies any files under
`TestMasters\RegressionProjects\final` for Final. The Final overrides cover
channel-specific provider lists and projected interfaces.

The event-handler fixture compiles and links the generated delegate stubs.
The STA fixture checks the generated `wWinMain` for a project with no
`AppContainerApplication` property. Both fixtures also produce XBF. The Simple
fixture builds and compares the source for its named-string cases with XBF
generation disabled by default. Enabling it reaches WMC0610 at the named
string in `NamedStrings.xaml`.

Build the feature fixtures with the same configuration and platform. From the
repository root in a Visual Studio Developer Command Prompt:

```cmd
set RegressionProjects=src\tests\xamlcompiler\Tests\RegressionProjects
msbuild "%RegressionProjects%\NonStandard\NonStandardCppWinRT\NonStandardCppWinRT\NonStandardCppWinRT.vcxproj" /p:Configuration=%Configuration% /p:Platform=x64
msbuild "%RegressionProjects%\Features\DeferLoadStrategy\CppWinRT\CppWinRT.vcxproj" /p:Configuration=%Configuration% /p:Platform=x64
msbuild "%RegressionProjects%\Features\MultiXamlFiles\MultipleViewsTestbedCppWinRT\MultipleViewsTestbedCppWinRT.vcxproj" /p:Configuration=%Configuration% /p:Platform=x64
msbuild "%RegressionProjects%\Features\BindPhasingTestBedCppWinRT\BindPhasingTestBedCppWinRT\BindPhasingTestBedCppWinRT.vcxproj" /p:Configuration=%Configuration% /p:Platform=x64
msbuild "%RegressionProjects%\Features\Metadata\MetadataTestbedCppWinRT\MetadataTestbedCppWinRT.vcxproj" /p:Configuration=%Configuration% /p:Platform=x64
msbuild "%RegressionProjects%\Features\Metadata\MetadataTestbedCppWinRT\MetadataTestbedCppWinRTIncremental.vcxproj" /p:Configuration=%Configuration% /p:Platform=x64
```

The multiple-view fixture also disables XBF generation by default because the
pinned writer rejects the named strings in the view resources. The compiler
still generates and compares both views. The metadata projects run the
array-property tests using the executables under
`%WinUIRoot%\x64\%Configuration%\bin`.

The remaining generated-code and native fixture tests require built regression
projects. Cases without current generated output still look for the legacy
`BuildOutput` tree.

`TestMSBuildTaskProxy` requires a separate `Microsoft.UI.Xaml.Markup.Compiler.dll`
beside `UnitTests.dll` and reports an inconclusive result when it is absent.
`TestProxies` exercises the compiler assemblies from the staged payload.

## Primitive and array metadata regressions

`Schema_CppWinRTArray*` and `Schema_ArrayTypeNamesPreserveOtherLanguages` cover
scalar and array type projection. `Schema_CppCXPrimitiveTypeNames` verifies that
the C++/CX scalar and array projections remain unchanged.
`Codegen_MetadataTestbedCppWinRT*` compares the generated metadata for both
ordinary and incremental C++/WinRT code generation. Scalars and array elements
use the same primitive mapping, including `winrt::guid` and `char16_t`, rather
than the unsupported `GUID` and `wchar_t` types for C++/WinRT boxing.

`Codegen_EventHandlingCppWinRT` covers XAML-attached delegates with `UInt32`,
`Guid`, and `Char` pass, fill, and receive arrays, plus a scalar out string.
The native fixture verifies that generated parameter declarations agree with
the C++/WinRT projection as well as with the codegen masters.

`Metadata_ArrayPropertiesCppWinRT*` launches each metadata testbed with
`--test-array-metadata`. This mode runs without creating a XAML application or
window. It exercises the generated `IXamlMetadataProvider` and `IXamlMember`
getters/setters on a plain WinRT model, including scalar `Char` and `Guid`
properties, empty arrays, invalid boxed array values, read-only properties, and
attached properties. Scalar `Char` cases include NUL, Unicode, surrogate, and
maximum UTF-16 code units. Both testbed projects must be built for the test
assembly's flavor.

The round trips use C++/WinRT's existing array boxing support. This projection
fix does not add generalized boxing for enum, custom-struct, or runtime-class
element types.

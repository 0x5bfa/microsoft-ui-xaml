# AppAnalysis

AppAnalysis reads XAML ETW events and writes rule findings to `AppAnalysisReport.xml`.
The accompanying XSLT formats the report. Recorded ETL files and live traces use the
same rule engine.

## Build and run

From a Developer PowerShell at the repository root, build the CLI and its rule DLL.

```powershell
msbuild src\tools\AppAnalysis\AppAnalysisTool.vcxproj /restore /p:Platform=x64 /p:Configuration=Debug
```

The executable, DLL, WinMDs, stylesheet, and event manifest are placed under
`artifacts/winui/x64/Debug/bin/AppAnalysis/`. Keep those files together when sharing the
tool. Use `/t:StageAppAnalysisDeployment /p:AppAnalysisDeploymentDir=<directory>`
with the same project to copy this payload to another directory. The report is written
to the current working directory.

```powershell
.\artifacts\winui\x64\Debug\bin\AppAnalysis\AppAnalysisTool.exe -start C:\Traces\input.etl
```

For a live trace, use an executable name or process ID in place of the ETL path.
The `-stop` command signals the running trace session to finish and close the report.

## Event processing and rule registration

```mermaid
sequenceDiagram
    participant CLI as AppAnalysisTool
    participant Session as TraceSession
    participant Engine as EventProcessor
    participant Rules as Rule sets and services
    participant Report as XML report
    CLI->>Rules: Activate and register built-in and selected extra rule sets
    Rules->>Engine: Register providers, event versions, and callbacks
    CLI->>Session: Open ETL or start live session
    loop Each ETW record
        Session->>Engine: ProcessEvent
        Engine->>Rules: Dispatch matching records through EtwEventWatcher
        Rules-->>CLI: Report rule findings
        CLI->>Report: Write findings, measurement, and source information
    end
    CLI->>Session: Stop and release the trace
    CLI->>Report: Close the report
```

`EventProcessor` dispatches by provider, event ID, and version. `EtwEventInfo` resolves the
event schema and `EtwEventRecord` reads typed payload fields. The trace supplies the
observations available to a rule. The manifest shipped with the tool lets the decoder look
up event schemas when they are unavailable on the machine.

`EtwRuleSet` groups rules and can contain other rule sets. The built-in rules cover
accessibility names, collapsed elements, dynamic binding, image decoding, list
virtualization, named resources, and UI thread utilization. Rules report findings through
`IRuleTriggeredEventArgs`. The source information service correlates element IDs, names,
and locations when the trace contains that data.

## Extensions

The CLI hosts the engine DLL through WinRT activation and uses its `ProcessEvent` export
to submit ETW records. An extra rule DLL is selected with `-ruleSet CustomRuleSet`.
The named runtime class in `CustomRuleSet.dll` supplies the rule set. Extra rules depend
on the published IDL contracts and the event interfaces, while the executable owns ETW
session control and report writing.

[AppAnalysis sources](../../src/tools/AppAnalysis/)

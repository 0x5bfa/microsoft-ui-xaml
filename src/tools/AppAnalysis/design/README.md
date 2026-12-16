# AppAnalysis design

The model describes how a host registers rules and processes an ETW trace. The native tool and DLL live in [tool](../tool) and [dll](../dll). [The event processor](../runtime/framework/EventProcessor.h) and [rule sets](../runtime/rules/EtwRuleSet.h) implement the analysis.

```mermaid
flowchart LR
    Host[AppAnalysis tool or host] --> Library[AppAnalysis DLL]
    Host --> Extensions[Extra rule DLLs]
    Library --> Processor[Analysis framework]
    Library --> BuiltIn[Built-in rules]
    Extensions --> Interfaces[Rule interfaces]
    Processor --> TDH
    BuiltIn --> TDH
    Extensions --> TDH
    TDH --> Events[ETW events and manifests]
```

- [Class model](Class%20Diagram.classdiagram), [processor model](Processor%20Class%20Diagram.classdiagram), and [rule model](Rule%20Class%20Diagram.classdiagram)
- [Rule setup sequence](Rules%20Setup.sequencediagram) and [processing sequence](Processing.sequencediagram)
- [Extensibility model](Extensibility.layerdiagram) and [shared UML model](ModelDefinition/AppAnalysisDesign.uml)

The original model XML and diagram layouts are kept together. From the repository root, run `MSBuild src/tools/AppAnalysis/design/AppAnalysisDesign.proj` to validate the XML inputs.

To debug offline trace analysis, build `AppAnalysisTool.vcxproj` for x64, then run `../Debug-AppAnalysis.ps1 <trace.etl>` from this directory. Use `-Configuration` for builds other than Debug or `-DebuggerPath` to select a WinDbg executable.

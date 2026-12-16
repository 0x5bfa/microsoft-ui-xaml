// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

namespace WinUI.CodeGen;

internal static class EtwManifest
{
    public static void Write(string sourceDirectory, string output)
    {
        string ReadFragment(string name) => File.ReadAllText(Path.Combine(sourceDirectory, name)).TrimEnd();

        File.WriteAllText(output, $"""
            <?xml version="1.0" encoding="utf-8" standalone="yes"?>
            <!-- Copyright (c) Microsoft Corporation. Licensed under the MIT License. See LICENSE in the project root for license information. -->
            <instrumentationManifest xmlns="http://schemas.microsoft.com/win/2004/08/events">
              <instrumentation xmlns:win="http://manifests.microsoft.com/win/2004/08/windows/events">
                <events>
            {ReadFragment("XamlEvents.xml")}
            {ReadFragment("XamlDiagnosticsEvents.xml")}
                </events>
              </instrumentation>
            {ReadFragment("EventMessages.xml")}
            </instrumentationManifest>

            """);
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using WinUI.CodeGen;

try
{
    switch (args)
    {
        case ["xaml", var project, var directory, var sdk, var version, var tools]:
            XamlInputs.Write(project, directory, sdk, version, tools);
            return 0;
        case ["manifest", var snapshot, var revision, var channel, var manifest]:
            XamlInputs.Manifest(snapshot, revision, channel, manifest);
            return 0;
        case ["client", var client]:
            XamlInputs.Client(client);
            return 0;
        case ["prepare", var source, var build, var channel, var sdkMetadata, .. var servers] when channel is "Preview" or "Final":
            Candidate.Prepare(Path.GetFullPath(source), Path.GetFullPath(build), channel == "Preview",
                Path.GetFullPath(sdkMetadata), servers.Select(Path.GetFullPath).ToArray());
            return 0;
        case ["generate", var settings]:
            Generator.Run(settings);
            return 0;
        case ["etw-manifest", var fragments, var manifest]:
            EtwManifest.Write(fragments, manifest);
            return 0;
        case ["trace-projection", var projection, var indexes, var output, .. var metadata] when metadata.Length > 0:
            Generator.WriteAbiTraceProjection(projection, indexes, output, metadata);
            return 0;
        case ["registrations", var output, var product, var platform, .. var servers] when servers.Length % 2 == 0:
            Registrations.WriteMerged(output, product, platform, servers);
            return 0;
        case ["resource-baseline", var dictionary, var baseline]:
            ResourceBaseline.Write(dictionary, baseline);
            return 0;
        case ["contract", var input, var output]:
        {
            using var metadata = new Winmd(input);
            var lines = Contract.Describe(metadata).ToArray();
            if (lines.Length == 0) throw new InvalidDataException($"{input} has no declarations");
            File.WriteAllLines(output, lines);
            return 0;
        }
        case ["exports", var dll, var file]:
        {
            var rows = Exports.Describe(dll).ToArray();
            if (rows.Length < 2) throw new InvalidDataException($"{dll} has no exports");
            File.WriteAllLines(file, rows);
            return 0;
        }
        default:
            Console.Error.WriteLine("Usage: WinUI.CodeGen prepare <repository> <configuration-directory> <Preview|Final> <sdk.winmd> [external-server.winmd ...]");
            Console.Error.WriteLine("Usage: WinUI.CodeGen generate <settings.json>");
            Console.Error.WriteLine("Usage: WinUI.CodeGen etw-manifest <source-directory> <output.man>");
            Console.Error.WriteLine("Usage: WinUI.CodeGen trace-projection <cppwinrt-directory> <index-directory> <output-directory> <input.winmd> ...");
            Console.Error.WriteLine("Usage: WinUI.CodeGen registrations <output-directory> <product.xml> <platform.xml|-> [input.winmd server.dll ...]");
            Console.Error.WriteLine("Usage: WinUI.CodeGen resource-baseline <generated-theme-dictionary.xaml> <output.cs>");
            Console.Error.WriteLine("Usage: WinUI.CodeGen exports <input.dll> <output.txt>");
            Console.Error.WriteLine("Usage: WinUI.CodeGen contract <input.winmd> <output.txt>");
            return 2;
    }
}
catch (Exception error) when (error is IOException or BadImageFormatException or InvalidDataException)
{
    Console.Error.WriteLine(error.Message);
    return 1;
}

// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Runtime.InteropServices.ComTypes;
using System.Text;
using Microsoft.Xaml.WidgetSpinner;
using Microsoft.Xaml.WidgetSpinner.Model;

namespace DumpXBF;

internal static class Program
{
    [UnmanagedFunctionPointer(CallingConvention.Winapi)]
    private delegate int Dump(IStream input, IStream output, int mode, out int errorCode);

    private static int Main(string[] arguments)
    {
        try
        {
            var useLegacyEncoding = arguments.Any(argument => argument.ToLowerInvariant() is "/v" or "/verbose" or "-v" or "-verbose");
            var args = arguments.Select(argument => argument.ToLowerInvariant() switch
            {
                "/v" or "/verbose" or "-v" or "-verbose" => "--verbose",
                "/nounicode" or "-nounicode" => "--nounicode",
                _ => argument,
            }).ToArray();
            if (useLegacyEncoding && !args.Contains("--nounicode"))
                Console.OutputEncoding = Encoding.Unicode;

            switch (args.Where(argument => argument != "--nounicode").ToArray())
            {
                case [var file]:
                    DumpFile(file, null, verbose: false);
                    break;
                case [var file, "--verbose"]:
                    DumpFile(file, null, verbose: true);
                    break;
                case [var file, "--compiler", var generator]:
                    DumpFile(file, Path.GetFullPath(generator), verbose: false);
                    break;
                case [var file, "--nodes"]:
                    Inspect(file, objects: false);
                    break;
                case [var file, "--objects"]:
                    Inspect(file, objects: true);
                    break;
                default:
                    Console.Error.WriteLine("Usage: DumpXbf FILE [--verbose | --compiler PATH-TO-GENXBF.DLL | --nodes | --objects] [--nounicode]");
                    return 2;
            }
            return 0;
        }
        catch (Exception error)
        {
            Console.Error.WriteLine(error.Message);
            return 1;
        }
    }

    private static void Inspect(string file, bool objects)
    {
        string failure = null;
        EventHandler<EventArgsWithMessage> onError = (_, args) => failure = args.Message;
        EventHandler<EventArgsWithMessage> onWarning = (_, args) => Console.Error.WriteLine(args.Message);
        ErrorService.Instance.Error += onError;
        ErrorService.Instance.Warning += onWarning;
        try
        {
            var inspection = new WidgetSpinner();
            var document = inspection.DeserializeXbfFile(file) ?? throw new InvalidDataException(failure);
            Console.WriteLine($"XBF {document.Metadata.XbfVersion}");
            if (objects)
            {
                var root = inspection.CreateObjectGraph(document) ?? throw new InvalidDataException(failure);
                foreach (var line in InspectionEntry.FromObject(root).Describe()) Console.WriteLine(line);
            }
            else
            {
                for (var index = 0; index < document.NodeStreams.Count; ++index)
                {
                    var stream = document.NodeStreams[index];
                    Console.WriteLine($"Stream {index} ({stream.Count} nodes)");
                    foreach (var node in stream) Console.WriteLine(node);
                }
            }
        }
        finally
        {
            ErrorService.Instance.Error -= onError;
            ErrorService.Instance.Warning -= onWarning;
        }
    }

    private static void DumpFile(string file, string generator, bool verbose)
    {
        using var input = File.OpenRead(file);
        using var header = new BinaryReader(input, Encoding.UTF8, leaveOpen: true);
        if (!header.ReadBytes(4).AsSpan().SequenceEqual("XBF\0"u8))
            throw new InvalidDataException("Invalid XBF signature.");
        header.ReadUInt32(); // Metadata length.
        header.ReadUInt32(); // Node stream length.
        var major = header.ReadUInt32();
        var minor = header.ReadUInt32();
        if (major == 1)
        {
            Console.WriteLine($"XBF {major}.{minor}");
            using var reader = new XBFReader(file, verbose);
            reader.Dump();
            return;
        }
        if (major != 2)
            throw new InvalidDataException($"Unsupported XBF major version {major}.");
        if (generator == null)
        {
            Inspect(file, objects: false);
            return;
        }
        if (!File.Exists(generator))
            throw new FileNotFoundException("The specified GenXbf.dll was not found.", generator);

        Console.WriteLine($"XBF {major}.{minor}");
        var module = NativeLibrary.Load(generator);
        try
        {
            var dump = Marshal.GetDelegateForFunctionPointer<Dump>(NativeLibrary.GetExport(module, "Dump"));
            input.Position = 0;
            using var source = new StreamImpl(input);
            using var output = new MemoryStream();
            using var destination = new StreamImpl(output);
            Marshal.ThrowExceptionForHR(dump(source, destination, 0, out var error));
            if (error != 0 || output.Length == 0)
                throw new InvalidDataException($"GenXbf did not produce an XBF dump (error {error}).");
            Console.Write(Encoding.Unicode.GetString(output.ToArray()).TrimStart('\uFEFF'));
        }
        finally
        {
            NativeLibrary.Free(module);
        }
    }
}

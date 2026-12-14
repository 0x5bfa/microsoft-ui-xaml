// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Runtime.InteropServices.ComTypes;
using System.Text;

namespace DumpXBF;

internal static class Program
{
    [UnmanagedFunctionPointer(CallingConvention.Winapi)]
    private delegate int Dump(IStream input, IStream output, int mode, out int errorCode);

    private static int Main(string[] args)
    {
        try
        {
            switch (args)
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
                default:
                    Console.Error.WriteLine("Usage: DumpXbf FILE [--verbose | --compiler PATH-TO-GENXBF.DLL]");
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
        Console.WriteLine($"XBF {major}.{minor}");
        if (major == 1)
        {
            using var reader = new XBFReader(file, verbose);
            reader.Dump();
            return;
        }
        if (major != 2)
            throw new InvalidDataException($"Unsupported XBF major version {major}.");
        if (generator == null || !File.Exists(generator))
            throw new FileNotFoundException("For XBF 2, supply the matching build's GenXbf.dll using --compiler.", generator);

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

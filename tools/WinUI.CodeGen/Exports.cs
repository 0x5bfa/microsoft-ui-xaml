// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using System.Reflection.Metadata;
using System.Reflection.PortableExecutable;

namespace WinUI.CodeGen;

// The public linker contract includes exports by ordinal and forwarded exports.
// Read the PE export directory without loading or initializing the component.
internal static class Exports
{
    public static IEnumerable<string> Describe(string path)
    {
        using var pe = new PEReader(File.OpenRead(path));
        var directory = pe.PEHeaders.PEHeader?.ExportTableDirectory
            ?? throw new BadImageFormatException("Missing PE header");
        if (directory.Size < 40) throw new BadImageFormatException("Missing export table");

        BlobReader Data(int rva) => pe.GetSectionData(rva).GetReader();
        string ReadString(int rva)
        {
            var data = Data(rva);
            int length = data.IndexOf(0);
            if (length < 0) throw new BadImageFormatException("Unterminated export name");
            return data.ReadUTF8(length);
        }

        var header = Data(directory.RelativeVirtualAddress);
        header.Offset = 16;
        uint ordinalBase = header.ReadUInt32();
        int addressCount = header.ReadInt32();
        int nameCount = header.ReadInt32();
        var addresses = Data(header.ReadInt32());
        var byIndex = new Dictionary<int, List<string>>();
        if (nameCount > 0)
        {
            var names = Data(header.ReadInt32());
            var ordinals = Data(header.ReadInt32());
            for (int i = 0; i < nameCount; i++)
            {
                int index = ordinals.ReadUInt16();
                if (index >= addressCount) throw new BadImageFormatException("Export index out of bounds");
                if (!byIndex.TryGetValue(index, out var aliases)) byIndex[index] = aliases = [];
                aliases.Add(ReadString(names.ReadInt32()));
            }
        }

        yield return $"Machine {pe.PEHeaders.CoffHeader.Machine}";
        for (int i = 0; i < addressCount; i++)
        {
            int rva = addresses.ReadInt32();
            if (rva == 0) continue;
            string name = byIndex.TryGetValue(i, out var aliases)
                ? string.Join(" ", aliases.Order(StringComparer.Ordinal)) : "NONAME";
            string forwarder = rva >= directory.RelativeVirtualAddress && rva - directory.RelativeVirtualAddress < directory.Size
                ? " -> " + ReadString(rva) : "";
            yield return $"#{ordinalBase + i} {name}{forwarder}";
        }
    }
}

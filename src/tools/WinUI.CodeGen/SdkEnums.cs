// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Reflection;
using System.Reflection.Metadata;

namespace WinUI.CodeGen;

internal sealed partial class Generator
{
    // These stable XBF types belong to Windows contracts rather than the WinUI WinMDs.
    // Select by full name to keep unrelated Windows.UI.Xaml types out of the WinUI tables.
    private static readonly string[] SdkEnumNames =
    [
        "Windows.ApplicationModel.DataTransfer.DataPackageOperation",
        "Windows.Devices.Input.PointerDeviceType",
        "Windows.Foundation.Collections.CollectionChange",
        "Windows.Globalization.DayOfWeek",
        "Windows.Media.Playback.FailedMediaStreamKind",
        "Windows.System.VirtualKey",
        "Windows.System.VirtualKeyModifiers",
        "Windows.UI.Core.CoreCursorType",
        "Windows.UI.Input.HoldingState",
        "Windows.UI.Text.FontStretch",
        "Windows.UI.Text.FontStyle",
        "Windows.UI.Text.TextDecorations",
        "Windows.UI.Xaml.Interop.TypeKind",
    ];

    private readonly SortedDictionary<string, bool> sdkEnums = new(StringComparer.Ordinal);

    private static (string Name, uint Value)[] ReadEnumMembers(Winmd source, TypeDefinition type, string name) =>
        type.GetFields().Select(source.Reader.GetFieldDefinition)
            .Where(field => !field.GetDefaultValue().IsNil).Select(field =>
            {
                // WinRT enums use Int32 or UInt32. Preserve the bits for signed and flag values.
                var constant = source.Reader.GetConstant(field.GetDefaultValue());
                if (constant.TypeCode is not (ConstantTypeCode.Int32 or ConstantTypeCode.UInt32))
                    throw new InvalidDataException($"Invalid WinRT enum constant in {name}");
                return (source.Text(field.Name), source.Reader.GetBlobReader(constant.Value).ReadUInt32());
            }).ToArray();

    private void ReadSdkEnums()
    {
        if (input.SdkMetadata is null) return;

        using var sdk = new Winmd(input.SdkMetadata);
        var requested = SdkEnumNames.ToHashSet(StringComparer.Ordinal);
        foreach (var handle in sdk.Reader.TypeDefinitions)
        {
            var name = sdk.Name(handle);
            if (!requested.Remove(name)) continue;
            var definition = sdk.Reader.GetTypeDefinition(handle);
            if (sdk.Name(definition.BaseType) != "System.Enum" ||
                (definition.Attributes & TypeAttributes.VisibilityMask) != TypeAttributes.Public)
                throw new InvalidDataException($"Expected a public SDK enum: {name}");
            var leaf = name[(name.LastIndexOf('.') + 1)..];
            if (!typeIds.TryGetValue(leaf, out var id) || id == 0 || !typeNamesById.TryAdd(id, name))
                throw new InvalidDataException($"Missing or conflicting stable enum index: {name}");
            enumMembers.Add(name, ReadEnumMembers(sdk, definition, name));
            sdkEnums.Add(name, sdk.Attributes(handle).Any(attribute => attribute.Name == "System.FlagsAttribute"));
            enums.Add(name);
        }
        if (requested.Count != 0)
            throw new InvalidDataException($"Missing SDK enums: {string.Join(", ", requested.Order(StringComparer.Ordinal))}");
    }
}

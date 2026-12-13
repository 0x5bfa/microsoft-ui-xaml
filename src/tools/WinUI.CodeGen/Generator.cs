// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using System.Globalization;
using System.Reflection.Metadata;
using System.Text;
using System.Text.Json;
using System.Text.RegularExpressions;

namespace WinUI.CodeGen;

internal sealed record Component(string Name, string Header, bool Handwritten = false, string[]? Implemented = null);
internal sealed record MetadataPair(string Contract, string Authoring);
internal sealed record GenerationInput(
    string[] Metadata, MetadataPair[] Pairs, string Tables, string Templates,
    string Prefix, Component[] Components, string Output, bool AllowIncompleteSurface = false);

internal sealed class Generator(GenerationInput input)
{
    private readonly Dictionary<string, RuntimeClass> classes = new(StringComparer.Ordinal);
    private readonly Dictionary<string, string> files = new(StringComparer.OrdinalIgnoreCase);
    private readonly List<string> pending = [];
    private readonly SortedDictionary<ushort, string> typeNamesById = [];
    private readonly HashSet<string> enums = new(StringComparer.Ordinal);
    private readonly Dictionary<string, string[]> enumMembers = new(StringComparer.Ordinal);
    private readonly HashSet<string> interfaces = new(StringComparer.Ordinal);
    private readonly Dictionary<string, ushort> typeIds = ReadTable(input.Tables, "Type");
    private readonly Dictionary<string, ushort> propertyIds = ReadTable(input.Tables, "Property");

    public static void Run(string path)
    {
        var input = JsonSerializer.Deserialize<GenerationInput>(File.ReadAllText(path))
            ?? throw new InvalidDataException($"Invalid generation settings in {path}");
        var generator = new Generator(input);
        generator.ReadClasses();
        generator.Emit();
        generator.Publish();
    }

    private static Dictionary<string, ushort> ReadTable(string folder, string group)
    {
        var ids = new Dictionary<string, ushort>(StringComparer.Ordinal);
        int row = 0;
        foreach (var line in File.ReadLines(Path.Combine(folder, $"StableXbf{group}Indexes.g.csv")))
        {
            var parts = line.Split(',');
            if (parts.Length != 3 || parts[0].Length == 0 || parts[1].Length == 0 ||
                !ushort.TryParse(parts[2], out ushort index) || row++ != index ||
                !ids.TryAdd(parts[0], index))
                throw new InvalidDataException($"Invalid XBF {group} entry: {line}");
        }
        string unknown = group == "Type" ? "UnknownType" : "UnknownType_UnknownProperty";
        if (!ids.TryGetValue(unknown, out var zero) || zero != 0)
            throw new InvalidDataException($"Missing XBF {group} sentinel");
        return ids;
    }

    private void ReadClasses()
    {
        var requested = input.Components.ToDictionary(c => c.Name, StringComparer.Ordinal);
        bool InternalFields(string name) => requested[name].Implemented is ["@fields"];
        var overrides = new Dictionary<string, RuntimeClass>(StringComparer.Ordinal);
        if (input.Pairs.Length == 0) throw new InvalidDataException("Missing authoring inputs");
        foreach (var pair in input.Pairs)
        {
            using var contract = new Winmd(pair.Contract);
            using var authoring = new Winmd(pair.Authoring);
            Model.CheckAuthoringPair(contract, authoring);
            foreach (var handle in authoring.Reader.TypeDefinitions)
            {
                string name = authoring.Name(handle);
                if (requested.ContainsKey(name) && !overrides.TryAdd(name, Model.Read(authoring, handle, InternalFields(name))))
                    throw new InvalidDataException($"Multiple authoring inputs for {name}");
            }
        }
        foreach (string path in input.Metadata)
        {
            using var source = new Winmd(path);
            foreach (var handle in source.Reader.TypeDefinitions)
            {
                string name = source.Name(handle);
                var definition = source.Reader.GetTypeDefinition(handle);
                if ((definition.Attributes & System.Reflection.TypeAttributes.Interface) != 0) interfaces.Add(name);
                if (source.Name(definition.BaseType) == "System.Enum")
                {
                    enums.Add(name);
                    if (name.StartsWith(input.Prefix + ".", StringComparison.Ordinal))
                        enumMembers[name] = definition.GetFields().Select(source.Reader.GetFieldDefinition)
                            .Where(f => !f.GetDefaultValue().IsNil).Select(f => source.Text(f.Name)).ToArray();
                }
                // Deferred template targets can be named before their classes are activated.
                string shortName = name[(name.LastIndexOf('.') + 1)..];
                if (name.StartsWith(input.Prefix + ".", StringComparison.Ordinal) &&
                    typeIds.TryGetValue(shortName, out var id) && id != 0 &&
                    !typeNamesById.TryAdd(id, name) && typeNamesById[id] != name)
                    throw new InvalidDataException($"Ambiguous XBF type {shortName}");
                if (!requested.ContainsKey(name)) continue;
                var model = Model.Read(source, handle, InternalFields(name));
                if (overrides.TryGetValue(name, out var enriched))
                {
                    // Merging can remove build-only attributes, but cannot change a property's identity.
                    if (model.Base != enriched.Base ||
                        !model.Properties.Select(p => (p.Name, p.Type, p.Writable, p.AttachedTarget, p.HasInstance)).SequenceEqual(
                            enriched.Properties.Select(p => (p.Name, p.Type, p.Writable, p.AttachedTarget, p.HasInstance))))
                        throw new InvalidDataException($"Mismatched authoring metadata for {name}");
                    model = enriched;
                }
                if (!classes.TryAdd(name, model)) throw new InvalidDataException($"Duplicate implementation of {name}");
            }
        }
        if (requested.Count == 0) throw new InvalidDataException("No components specified");
        foreach (string name in requested.Keys)
            if (!classes.ContainsKey(name)) throw new InvalidDataException($"Missing runtime class {name}");
    }

    // The projection owns C++ spelling (overloads, passing conventions and generics).
    // Consume the component declarations from the pinned cppwinrt tool, never edit them.
    private sealed record Method(string Declaration, string ReturnType, string Name, string Parameters, bool Static);
    private static IEnumerable<Method> Declarations(string path)
    {
        foreach (string line in File.ReadLines(path))
        {
            if (!line.StartsWith("        ", StringComparison.Ordinal) || !line.EndsWith(';')) continue;
            if (line.EndsWith("() = default;", StringComparison.Ordinal)) continue;
            var match = Regex.Match(line.Trim(), @"^(static )?(.+) (\w+)\((.*)\)(?: noexcept)?;$");
            if (!match.Success)
            {
                // The implementation supplies constructor overloads.
                if (Regex.IsMatch(line.Trim(), @"^\w+\(.*\);$")) continue;
                throw new InvalidDataException($"Unrecognized component declaration in {path}: {line}");
            }
            yield return new Method(line.Trim()[..^1], match.Groups[2].Value, match.Groups[3].Value,
                match.Groups[4].Value, match.Groups[1].Success);
        }
    }

    private static string DefaultValue(Property property, string cpp, string owner)
    {
        if (property.Default is not string s) return $"::mux::runtime::default_value<{cpp}>()";
        if (property.Type == "Boolean" && s is "true" or "false") return $"winrt::box_value({s})";
        if (property.Type == "Double" && double.TryParse(s, NumberStyles.Float, CultureInfo.InvariantCulture, out double d)
            && double.IsFinite(d)) return $"winrt::box_value(double({d:R}))";
        if (s == owner + "::sc_default" + property.Name)
            return $"::mux::runtime::box(static_cast<{cpp}>(D::Default{property.Name}()))";
        string enumPrefix = "winrt::" + property.Type.Split('.')[^1] + "::";
        if (s.StartsWith(enumPrefix, StringComparison.Ordinal) && Regex.IsMatch(s[enumPrefix.Length..], @"^[a-zA-Z_]\w*$"))
            return $"winrt::box_value({cpp}::{s[enumPrefix.Length..]})";
        throw new InvalidDataException($"{property.Name}: invalid {property.Type} default '{s}'");
    }

    private string Stem(RuntimeClass model)
    {
        if (!model.Name.StartsWith(input.Prefix + ".", StringComparison.Ordinal))
            throw new InvalidDataException($"{model.Name} is outside {input.Prefix}");
        return model.Name[(input.Prefix.Length + 1)..];
    }

    // Connect a class handler only when its routed event and its projected
    // override both exist. This also handles differences between channels.
    private readonly Dictionary<string, Method> routedOverrides = new(StringComparer.Ordinal);
    private void ReadRoutedOverrides()
    {
        if (!classes.ContainsKey(input.Prefix + ".Controls.Control")) return;
        var events = Declarations(Path.Combine(input.Templates, "UIElement.h"))
            .Where(m => !m.Static && m.ReturnType == "winrt::event_token")
            .Select(m => m.Name).ToHashSet(StringComparer.Ordinal);
        foreach (var m in Declarations(Path.Combine(input.Templates, "Controls.Control.h")))
        {
            if (m.Static || !m.Name.StartsWith("On", StringComparison.Ordinal) || !events.Contains(m.Name[2..])) continue;
            if (m.ReturnType != "void" || !m.Parameters.Contains(" const& ", StringComparison.Ordinal) || m.Parameters.Contains(','))
                throw new InvalidDataException($"Unexpected routed handler {m.Declaration}");
            routedOverrides.Add(m.Name[2..], m);
        }
    }

    private void EmitProperties(RuntimeClass model, StringBuilder header, StringBuilder registry)
    {
        bool root = model.Base is "Object" or "System.Object";
        if (!classes.TryGetValue(model.Base, out var parent) && !root)
            throw new InvalidDataException($"{model.Name}: missing implementation of {model.Base}");

        string stem = Stem(model);
        var methods = Declarations(Path.Combine(input.Templates, stem + ".h")).ToList();
        string name = model.ShortName;
        string inheritance = parent == null ? "" : ", " + parent.Implementation;
        string weak = parent == null ? "" : "winrt::weak_ref<D> get_weak() { return this->template public_weak<D>(); }";
        header.AppendLine($$"""
            #pragma once
            #include "{{stem}}.g.h"
            namespace {{model.Namespace}}::implementation::generated
            {
                template<class D> struct {{name}}T : implementation::{{name}}T<D{{inheritance}}>
                {
                    {{weak}}
            """);

        foreach (var p in model.Properties)
        {
            bool attached = p.AttachedTarget != null;
            string getter = attached ? "Get" + p.Name : p.Name;
            string setter = attached ? "Set" + p.Name : p.Name;
            var get = methods.SingleOrDefault(m => m.Name == getter && m.Static == attached && m.ReturnType != "void");
            var set = methods.SingleOrDefault(m => m.Name == setter && m.Static == attached && m.ReturnType == "void");
            if (get == null && (p.Type != "Object" || p.Writable) || (set != null) != p.Writable)
                throw new InvalidDataException($"{model.Name}.{p.Name} projection and metadata disagree");
            string cpp = get?.ReturnType ?? "winrt::Windows::Foundation::IInspectable";
            string descriptor = p.Name + "Descriptor";
            ushort stable = propertyIds.GetValueOrDefault(name + "_" + p.Name);
            ushort owner = typeIds.GetValueOrDefault(name);
            string flags = string.Join(", ", new[] { p.ExcludeFromVisualTree, attached, p.Writable }.Select(b => b ? "true" : "false"));
            string target = "winrt::" + (p.AttachedTarget ?? model.Name).Replace(".", "::");
            string coerce = "nullptr";
            if (p.Validate != null)
            {
                coerce = $"&Coerce{p.Name}";
                header.AppendLine($$"""
                        static ::mux::runtime::Object Coerce{{p.Name}}(::mux::runtime::Object const& source)
                        {
                            auto value = ::mux::runtime::read<{{cpp}}>(source);
                            D::{{p.Validate}}(value);
                            return ::mux::runtime::box(value);
                        }
                """);
            }
            header.AppendLine($$"""
                    static ::mux::runtime::Object Initial{{p.Name}}()
                    {
                        if constexpr (requires { D::Default{{p.Name}}(); }) return ::mux::runtime::box(D::Default{{p.Name}}());
                        return {{DefaultValue(p, cpp, model.ShortName)}};
                    }
                    inline static constexpr ::mux::runtime::Property {{descriptor}}{
                        L"{{model.Name}}", L"{{p.Name}}", {{owner}}, {{stable}}, {{flags}},
                        &Initial{{p.Name}}, &::mux::runtime::values_equal<{{cpp}}>, &::mux::runtime::validate_value<{{cpp}}>,
                        &::mux::runtime::applies_to<{{target}}>, {{coerce}}
                    };
            """);
            registry.AppendLine($"    &{model.Implementation}::{descriptor},");
            string identifier = p.Name + "Property";
            if (p.HasIdentifier)
            {
                var marker = methods.Single(m => m.Name == identifier && m.Static);
                methods.Remove(marker);
                header.AppendLine($"        {marker.Declaration} {{ return ::mux::runtime::property({descriptor}); }}");
            }
            string dp = p.HasIdentifier ? identifier + "()" : $"::mux::runtime::property({descriptor})";
            if (attached && p.HasInstance)
            {
                var read = methods.Single(m => !m.Static && m.Name == p.Name && m.ReturnType == cpp);
                methods.Remove(read);
                header.AppendLine($"        {read.Declaration} {{ return ::mux::runtime::read<{cpp}>(this->GetValue({dp})); }}");
                if (p.Writable)
                {
                    var write = methods.Single(m => !m.Static && m.Name == p.Name && m.ReturnType == "void");
                    methods.Remove(write);
                    header.AppendLine($"        {write.Declaration} {{ this->SetValue({dp}, ::mux::runtime::box({write.Parameters.Split(' ')[^1]})); }}");
                }
            }
            if (get != null)
            {
                methods.Remove(get);
                string receiver = attached ? get.Parameters.Split(' ')[^1] + "." : "this->";
                const string vector = "winrt::Windows::Foundation::Collections::IVector<";
                if (attached && !p.Writable && cpp.StartsWith(vector, StringComparison.Ordinal))
                {
                    string item = cpp[vector.Length..^1];
                    header.AppendLine($"        {get.Declaration} {{ return ::mux::runtime::attached_list<{item}>({get.Parameters.Split(' ')[^1]}, {descriptor}); }}");
                }
                else
                {
                    header.AppendLine($"        {get.Declaration} {{ return ::mux::runtime::read<{cpp}>({receiver}GetValue({dp})); }}");
                }
            }
            if (set != null)
            {
                methods.Remove(set);
                string receiver = attached ? set.Parameters.Split(',')[0].Split(' ')[^1] + "." : "this->";
                string argument = set.Parameters.Split(' ')[^1];

                header.AppendLine($"        {set.Declaration} {{ {receiver}SetValue({dp}, ::mux::runtime::box({argument})); }}");
            }
        }
        // The isolated target names the methods supplied by the implementation.
        // A stale entry is an error, even when other members are still pending.
        var implemented = input.Components.Single(c => c.Name == model.Name).Implemented ?? [];
        if (implemented is ["@fields"]) implemented = [];
        foreach (string nameOfMethod in implemented)
            if (methods.RemoveAll(m => m.Name == nameOfMethod) == 0)
                throw new InvalidDataException($"{model.Name}: no matching method {nameOfMethod}");

        if (stem == "Controls.Control")
        {
            foreach (var (eventName, callback) in routedOverrides)
            {
                if (!methods.Remove(callback)) throw new InvalidDataException($"Missing class handler {callback.Name}");
                string argument = callback.Parameters.Split(' ')[^1];
                header.AppendLine($$"""
                        virtual {{callback.Declaration}} {}
                        void class_{{eventName}}({{callback.Parameters}}) override
                        {
                            this->overridable().{{callback.Name}}({{argument}});
                        }
                    """);
            }
        }

        foreach (var add in methods.Where(m => m.ReturnType == "winrt::event_token" && !m.Static).ToArray())
        {
            var remove = methods.Single(m => m.Name == add.Name && m.Parameters.StartsWith("winrt::event_token ", StringComparison.Ordinal));
            methods.Remove(add);
            methods.Remove(remove);
            var handler = add.Parameters[..add.Parameters.LastIndexOf(" const&", StringComparison.Ordinal)];
            var id = methods.SingleOrDefault(m => m.Static && m.Name == add.Name + "Event" &&
                m.Parameters.Length == 0 && m.ReturnType == "winrt::" + input.Prefix.Replace(".", "::") + "::RoutedEvent");
            if (stem == "UIElement" && routedOverrides.TryGetValue(add.Name, out var callback))
            {
                string argument = callback.Parameters.Split(' ')[^1];
                header.AppendLine($$"""
                        virtual void class_{{add.Name}}({{callback.Parameters}}) {}
                        void dispatch_{{add.Name}}({{callback.Parameters}})
                        {
                            if (!::mux::runtime::handled({{argument}})) class_{{add.Name}}({{argument}});
                            this->template raise<{{handler}}>(L"{{model.Name}}.{{add.Name}}", static_cast<D*>(this)->self(), {{argument}});
                        }
                    """);
            }
            if (id != null)
            {
                methods.Remove(id);
                header.AppendLine($"        {id.Declaration} {{ return D::template event_id<{handler}>(L\"{model.Name}.{add.Name}\"); }}");
            }
            if (root)
            {
                header.AppendLine($"        winrt::event<{handler}> m_{add.Name};");
                header.AppendLine($"        {add.Declaration} {{ return m_{add.Name}.add({add.Parameters.Split(' ')[^1]}); }}");
                header.AppendLine($"        {remove.Declaration} {{ m_{add.Name}.remove({remove.Parameters.Split(' ')[^1]}); }}");
                continue;
            }
            header.AppendLine($"        {add.Declaration} {{ return this->AddEvent(L\"{model.Name}.{add.Name}\", {add.Parameters.Split(' ')[^1]}); }}");
            header.AppendLine($"        {remove.Declaration} {{ this->RemoveEvent(L\"{model.Name}.{add.Name}\", {remove.Parameters.Split(' ')[^1]}); }}");
        }
        // Only the isolated migration target may carry members not yet ported.
        // Keep the exact outstanding signatures available to the comparison run.
        foreach (var method in methods)
        {
            pending.Add($"{model.Name} {method.Declaration}");
            if (!input.AllowIncompleteSurface || method.Declaration.EndsWith("noexcept", StringComparison.Ordinal))
                throw new InvalidDataException($"No implementation for {pending[^1]}");
            header.AppendLine($"        {method.Declaration} {{ throw winrt::hresult_not_implemented(); }}");
        }
        header.AppendLine("    };\n}");
    }

    private void Emit()
    {
        ReadRoutedOverrides();
        var module = new StringBuilder();
        var includes = new StringBuilder();
        var properties = new StringBuilder();
        var constructors = new StringBuilder();
        var localConstructors = new StringBuilder();
        var collections = new StringBuilder();
        var conversions = new StringBuilder();
        var typeNames = new StringBuilder();
        var typeSetters = new StringBuilder();
        var objectSetters = new StringBuilder();
        var localSetters = new StringBuilder();
        var activators = new StringBuilder();
        var emitted = new HashSet<string>(StringComparer.Ordinal);
        var setterEnums = new HashSet<string>(StringComparer.Ordinal);
        var components = input.Components.ToDictionary(c => c.Name);
        void Visit(Component component)
        {
            if (!emitted.Add(component.Name)) return;
            var model = classes[component.Name];
            if (components.TryGetValue(model.Base, out var parent)) Visit(parent);
            string name = model.ShortName;
            string stem = Stem(model);
            if (!component.Handwritten)
            {
                var header = new StringBuilder();
                EmitProperties(model, header, properties);
                files.Add($"{stem}.mux.g.h", header.ToString());
            }
            foreach (var p in model.Properties)
            {
                if (model.PublicSetters.Contains(p.Name) && propertyIds.GetValueOrDefault(name + "_" + p.Name) == 0 &&
                    enumMembers.TryGetValue(p.Type, out var members))
                {
                    // Local enum values have no stable XBF type number. The writer
                    // stores their names as strings for conversion by the target.
                    localSetters.AppendLine($"if (name == L\"{model.Name}\" && local.name == L\"{p.Name}\")");
                    localSetters.AppendLine("    if (auto text = value.try_as<hstring>()) {");
                    foreach (var member in members)
                        localSetters.AppendLine($"        if (*text == L\"{member}\") {{ owner.as<{model.Namespace}::{name}>().{p.Name}(winrt::{p.Type.Replace(".", "::")}::{member}); return; }}");
                    localSetters.AppendLine("        throw hresult_invalid_argument(L\"Unknown XAML enum value\");\n    }");
                }
                if (p.Type is "Windows.Foundation.Point" or "Windows.UI.Text.FontWeight" or
                    "Microsoft.UI.Xaml.Media.Brush" or "Microsoft.UI.Xaml.Media.FontFamily" or "Microsoft.UI.Xaml.GridLength" &&
                    propertyIds.TryGetValue(name + "_" + p.Name, out var id) && id != 0)
                    conversions.AppendLine($"case {id}: return scalar<winrt::{p.Type.Replace(".", "::")}>(value, previous);");
            }
            // Non-DP properties in a node stream use the projected accessor.
            var accessors = Declarations(Path.Combine(input.Templates, stem + ".h")).ToArray();
            foreach (var method in accessors)
            {
                if (method.Static || (!component.Handwritten && component.Implemented?.Contains(method.Name) != true)) continue;
                propertyIds.TryGetValue(name + "_" + method.Name, out var id);
                var access = $"owner.as<{model.Namespace}::{name}>().{method.Name}";
                if (id != 0 && method.Parameters.Length == 0 && (method.ReturnType.EndsWith("Collection", StringComparison.Ordinal) ||
                    method.ReturnType.StartsWith("winrt::Windows::Foundation::Collections::IMap<", StringComparison.Ordinal) ||
                    method.ReturnType.StartsWith("winrt::Windows::Foundation::Collections::IVector<", StringComparison.Ordinal) ||
                    method.ReturnType.EndsWith("::ResourceDictionary", StringComparison.Ordinal)))
                    collections.AppendLine($"case {id}: return {access}();");
                if (!model.PublicSetters.Contains(method.Name)) continue;
                if (id != 0 && method.Parameters.StartsWith("winrt::Windows::UI::Xaml::Interop::TypeName const& ", StringComparison.Ordinal))
                    typeSetters.AppendLine($"case {id}: {access}(value); return;");
                if (id != 0 && method.ReturnType == "void" && method.Parameters.StartsWith("winrt::Windows::Foundation::TimeSpan ", StringComparison.Ordinal))
                    objectSetters.AppendLine($"case {id}: {access}(time_span(value)); return;");
                if (method.ReturnType == "void" && method.Parameters.Contains(" const& ", StringComparison.Ordinal))
                {
                    string type = method.Parameters.Split(' ')[0];
                    if (!accessors.Any(g => g.Name == method.Name && g.Parameters.Length == 0 && g.ReturnType == type))
                        continue;
                    string projected = type.StartsWith("winrt::", StringComparison.Ordinal) ? type[7..].Replace("::", ".") : type;
                    if (enums.Contains(projected)) setterEnums.Add(projected);
                    string? argument = projected switch
                    {
                        "Windows.Foundation.IInspectable" => "value",
                        "Microsoft.UI.Xaml.PropertyPath" => "property_path(value)",
                        "hstring" => "unbox_value<hstring>(value)",
                        _ when enums.Contains(projected) => $"unbox_value<{type}>(value)",
                        _ when classes.ContainsKey(projected) || interfaces.Contains(projected) => $"value.as<{type}>()",
                        _ => null
                    };
                    if (argument == null) continue;
                    if (id == 0)
                        localSetters.AppendLine($"if (name == L\"{model.Name}\" && local.name == L\"{method.Name}\") {{ {access}({argument}); return; }}");
                    else
                        objectSetters.AppendLine($"case {id}: {access}({argument}); return;");
                }
            }
            includes.AppendLine($"#include \"{component.Header}\"");
            // A collection or event argument without a public constructor may
            // have no activation factory in the C++/WinRT component.
            if (!File.ReadLines(Path.Combine(input.Templates, stem + ".h")).Any(
                line => line.EndsWith("::factory_implementation", StringComparison.Ordinal)))
            {
                module.AppendLine($"#include \"{stem}.g.cpp\"");
                return;
            }
            module.AppendLine($$"""
                namespace {{model.Namespace}}::factory_implementation
                {
                    struct {{name}} : ::mux::runtime::factory_base<implementation::{{name}}, {{name}}T<{{name}}, implementation::{{name}}>> {};
                }
                """);
            module.AppendLine($"#include \"{stem}.g.cpp\"");
            if (typeIds.TryGetValue(name, out var stable) && stable != 0)
                constructors.AppendLine($"case {stable}: return construct<{model.Namespace}::{name}>();");
            else
                localConstructors.AppendLine($"if (name == L\"{model.Name}\") return construct<{model.Namespace}::{name}>();");
            activators.AppendLine($$"""
                    { L"{{model.Name}}", {{typeIds.GetValueOrDefault(name)}}, []() -> winrt::Windows::Foundation::IActivationFactory {
                        return winrt::make<{{model.Namespace}}::factory_implementation::{{name}}>();
                    } },
                """);
        }

        foreach (var c in input.Components.OrderBy(c => c.Name, StringComparer.Ordinal)) Visit(c);
        string code = $$"""
            #pragma once
            {{includes}}
            namespace mux::runtime
            {
                inline constexpr Property const* properties[] = {
            {{properties}}    };
            }
            """;
        files.Add("WinUI.types.g.h", code);
        files.Add("WinUI.module.g.h", $$"""
            #include "WinUI.types.g.h"
            {{module}}
            namespace mux::runtime
            {
                inline constexpr Factory factories[] = {
            {{activators}}    };
            }
            """);
        files.Add("WinUI.xbf.g.inl", constructors.ToString());
        files.Add("WinUI.local.g.inl", localConstructors.ToString());
        files.Add("WinUI.xamlNames.g.inl", string.Concat(emitted.Order(StringComparer.Ordinal)
            .Select(name => $"    L\"{name}\",{Environment.NewLine}")));
        files.Add("WinUI.collections.g.inl", collections.ToString());
        files.Add("WinUI.conversions.g.inl", conversions.ToString());
        var symbols = new StringBuilder();
        foreach (var name in new[] { "Storyboard", "ObjectAnimationUsingKeyFrames", "DiscreteObjectKeyFrame", "Setter",
            "TemplateBinding", "DeferredElement", "Binding" })
            symbols.AppendLine($"inline constexpr uint16_t {name} = {typeIds[name]};");
        foreach (var name in new[] { "VisualStateManager_VisualStateGroups", "Storyboard_Children",
            "Storyboard_TargetName", "Storyboard_TargetProperty", "ObjectAnimationUsingKeyFrames_KeyFrames",
            "ObjectKeyFrame_KeyTime", "ObjectKeyFrame_Value", "Setter_Target", "Setter_Value",
            "TemplateBinding_Property", "Binding_Source" })
            symbols.AppendLine($"inline constexpr uint16_t {name} = {propertyIds[name]};");
        files.Add("WinUI.states.g.inl", symbols.ToString());
        var scalars = new StringBuilder();
        foreach (var (name, cpp) in new (string, string)[] {
            ("Boolean", "bool"), ("Color", "winrt::Windows::UI::Color"), ("CornerRadius", "xaml::CornerRadius"),
            ("Double", "double"), ("Int32", "int32_t"), ("Point", "winrt::Windows::Foundation::Point"),
            ("FontFamily", "xaml::Media::FontFamily"), ("String", "hstring"), ("Thickness", "xaml::Thickness") })
            scalars.AppendLine($"case {typeIds[name]}: return scalar<{cpp}>(value);");
        files.Add("WinUI.scalars.g.inl", scalars.ToString());
        var constants = new StringBuilder();
        foreach (var name in classes.Values.SelectMany(c => c.Properties).Select(p => p.Type)
            .Concat(setterEnums)
            .Where(enums.Contains).Distinct(StringComparer.Ordinal).Order(StringComparer.Ordinal))
        {
            string shortName = name[(name.LastIndexOf('.') + 1)..];
            if (typeIds.TryGetValue(shortName, out var id) && id != 0)
                constants.AppendLine($"case {id}: return box_value(static_cast<winrt::{name.Replace(".", "::")}>(value));");
        }
        files.Add("WinUI.enums.g.inl", constants.ToString());
        foreach (var (id, name) in typeNamesById)
            typeNames.AppendLine($"case {id}: return L\"{name}\";");
        files.Add("WinUI.names.g.inl", typeNames.ToString());
        files.Add("WinUI.typeSetters.g.inl", typeSetters.ToString());
        files.Add("WinUI.objectSetters.g.inl", objectSetters.ToString());
        files.Add("WinUI.localSetters.g.inl", localSetters.ToString());
        files.Add("unported.txt", string.Join("\n", pending));
    }

    private void Publish()
    {
        // Own only listed files in the dedicated output directory. A failed
        // generation never publishes a partial model or a new output manifest.
        Directory.CreateDirectory(input.Output);
        string manifest = Path.Combine(input.Output, "WinUI.outputs");
        if (File.Exists(manifest))
        {
            foreach (string name in File.ReadLines(manifest))
            {
                if (name == Path.GetFileName(name) && name.EndsWith(".mux.g.h", StringComparison.Ordinal) && !files.ContainsKey(name))
                    File.Delete(Path.Combine(input.Output, name));
            }
        }
        files.Add("WinUI.outputs", string.Join("\n", files.Keys.Order(StringComparer.Ordinal)));
        foreach (var (name, value) in files)
        {
            string path = Path.Combine(input.Output, name);
            string content = value.TrimEnd().ReplaceLineEndings("\r\n") + "\r\n";
            if (!File.Exists(path) || File.ReadAllText(path) != content)
                File.WriteAllText(path, content);
        }
        Console.WriteLine($"Generated {classes.Count} implementations, {classes.Values.Sum(c => c.Properties.Count)} properties, {pending.Count} pending members");
    }
}

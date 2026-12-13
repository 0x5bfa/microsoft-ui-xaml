// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Inspection.h"

namespace mux::diagnostics
{
    namespace
    {
        std::wstring shortName(std::wstring value)
        {
            if (auto split = value.rfind(L"::implementation::"); split != std::wstring::npos)
                value.erase(0, split + std::wstring_view(L"::implementation::").size());
            return value;
        }

        Address graphPointer(Debugger& debugger)
        {
            // Graph::get owns a function-local static winrt::com_ptr<Graph>.
            // The spelling of local static names depends on the PDB reader.
            auto address = debugger.match(L"*mux::runtime::Graph*get*graph");
            return debugger.pointer(address);
        }

        Address weakKey(Debugger& debugger, Address weak)
        {
            if (!weak) return 0;
            auto name = debugger.className(weak);
            if (!name.ends_with(L"::Weak")) return 0;
            Value wrapper{ debugger.completeObject(weak), debugger.type(name) };
            return debugger.ptr(wrapper, L"visible._Ptr");
        }

        std::wstring boxedValue(Debugger& debugger, Value value, unsigned depth = 0)
        {
            if (depth > 4) return {};
            TypeKind kind{};
            check(value.type->GetTypeKind(&kind), L"Boxed type");
            if (kind == TypeTypedef)
                return boxedValue(debugger, { value.address, elementType(value.type) }, depth + 1);

            auto name = nameOf(value.type.Get());
            if (name == L"winrt::hstring")
            {
                auto pointer = debugger.pointer(value.address);
                if (!pointer) return L"\"\"";
                Value header{ pointer, debugger.type(L"winrt::impl::hstring_header") };
                auto length = debugger.read<ULONG>(debugger.field(header, L"length").address);
                return L"\"" + debugger.text(debugger.ptr(header, L"ptr"), length) + L"\"";
            }
            if (kind == TypeUDT)
            {
                ComPtr<IDebugHostSymbolEnumerator> fields;
                check(value.type->EnumerateChildren(SymbolField, nullptr, &fields), L"Boxed fields");
                std::wstring result;
                for (unsigned index = 0; index < 32; ++index)
                {
                    ComPtr<IDebugHostSymbol> symbol;
                    if (fields->GetNext(&symbol) != S_OK) break;
                    auto field = nameOf(symbol.Get());
                    auto member = debugger.find(value, field);
                    if (!member) continue;
                    auto text = boxedValue(debugger, member, depth + 1);
                    if (text.empty()) continue;
                    if (!result.empty()) result += L", ";
                    result += field + L"=" + text;
                }
                return result.empty() ? result : L"{ " + result + L" }";
            }
            if (kind != TypeEnum && kind != TypeIntrinsic) return {};
            auto bytes = sizeOf(value.type);
            if (bytes > sizeof(Address)) return {};
            Address raw{};
            debugger.read(value.address, &raw, static_cast<ULONG>(bytes));
            if (kind == TypeEnum)
            {
                ULONG id{};
                wchar_t label[512]{};
                if (SUCCEEDED(debugger.symbols->GetTypeIdWide(debugger.image, name.c_str(), &id)) &&
                    debugger.symbols->GetConstantNameWide(debugger.image, id, raw, label, ARRAYSIZE(label), nullptr) == S_OK)
                    return label;
                return std::to_wstring(raw);
            }
            IntrinsicKind intrinsic{};
            check(value.type->GetIntrinsicType(&intrinsic, nullptr), L"Boxed scalar type");
            if (intrinsic == IntrinsicBool) return raw ? L"true" : L"false";
            if (intrinsic == IntrinsicFloat)
            {
                if (bytes == 4) return std::format(L"{}", debugger.read<float>(value.address));
                if (bytes == 8) return std::format(L"{}", debugger.read<double>(value.address));
                return {};
            }
            if (intrinsic == IntrinsicInt || intrinsic == IntrinsicLong)
            {
                auto shift = (8 - bytes) * 8;
                return std::to_wstring(static_cast<int64_t>(raw << shift) >> shift);
            }
            return std::to_wstring(raw);
        }

        std::wstring describe(Debugger& debugger, Address object)
        {
            if (!object) return L"null";
            auto name = debugger.className(object);
            if (name.starts_with(L"winrt::impl::reference<"))
            {
                try
                {
                    Value box{ debugger.completeObject(object), debugger.type(name) };
                    auto text = boxedValue(debugger, debugger.field(box, L"m_value"));
                    if (!text.empty()) return text;
                }
                catch (Error const& error)
                {
                    if (error.result == E_ABORT) throw;
                    // A partial dump can still identify the box by its vtable.
                }
            }
            return shortName(name) + L" @ " + hex(object);
        }

        Value edgeFor(Debugger& debugger, Address token)
        {
            auto type = debugger.type(L"mux::runtime::Lifetime::Edge");
            auto offset = debugger.field({ 0, type }, L"token").address;
            return { token - offset, type };
        }

        std::wstring edgeValue(Debugger& debugger, Address token)
        {
            auto edge = edgeFor(debugger, token);
            auto managed = debugger.ptr(edge, L"managed");
            if (managed) return L"IReferenceTrackerTarget @ " + hex(managed);
            return describe(debugger, debugger.ptr(edge, L"strong"));
        }
    }

    Snapshot::Snapshot(Debugger& source) : debugger(source)
    {
        debugger.attach();
        Value graph{ graphPointer(debugger), debugger.type(L"mux::runtime::Graph") };
        if (!graph.address) return;
        auto lifetime = debugger.type(L"mux::runtime::Lifetime");
        auto thread = debugger.type(L"mux::runtime::Thread");
        std::map<Address, Address> visible;
        std::wstring firstError;
        for (auto const& pair : debugger.entries(debugger.field(graph, L"owners")))
        {
            try
            {
                Node node;
                auto owner = debugger.ptr(pair, L"first");
                node.lifetime = { debugger.ptr(pair, L"second"), lifetime };
                if (debugger.ptr(node.lifetime, L"m_owner") != owner)
                    throw Error{ L"Tracker owner mismatch" };
                Value apartment{ debugger.ptr(node.lifetime, L"m_thread._Ptr"), thread };
                node.thread = debugger.read<DWORD>(debugger.field(apartment, L"id").address);
                auto name = debugger.className(owner);
                auto type = debugger.type(name);
                auto tracking = debugger.field({ 0, type }, L"tracking").address;
                auto address = node.lifetime.address - tracking;
                node.object = { address, type };
                node.name = shortName(name);
                auto association = debugger.find(node.object, L"association");
                auto bounds = debugger.find(node.object, L"bounds");
                node.visual = association && bounds && debugger.find(node.object, L"layoutSlot");
                if (node.visual)
                {
                    node.bounds = debugger.read<Bounds>(bounds.address);
                    node.root = debugger.ptr(node.object, L"root");
                    node.detached = debugger.read<bool>(debugger.field(node.object, L"detached").address);
                    try
                    {
                        node.parent = weakKey(debugger, debugger.pointer(association.address));
                    }
                    catch (Error const& error)
                    {
                        if (error.result == E_ABORT) throw;
                        ++missing;
                    }
                    visible.emplace(debugger.ptr(node.lifetime, L"m_visible._Ptr"), address);
                }
                owners.emplace(owner, address);
                nodes.emplace(address, std::move(node));
            }
            catch (Error const& error)
            {
                if (error.result == E_ABORT) throw;
                if (++missing == 1 && nodes.empty()) firstError = error.message;
            }
        }
        if (nodes.empty() && missing) throw Error{ L"Unable to read tracked objects. " + firstError };

        // Weak::visible shares the Lifetime's visibility flag. Weak wrappers
        // themselves are distinct, so comparing IWeakReference* is incorrect.
        for (auto& [address, node] : nodes)
        {
            if (!node.visual || !node.parent) continue;
            auto it = visible.find(node.parent);
            node.parent = it == visible.end() ? 0 : it->second;
            if (node.parent) nodes.at(node.parent).children.push_back(address);
        }
    }

    Node& Snapshot::get(Address address)
    {
        if (auto it = owners.find(address); it != owners.end()) address = it->second;
        if (!nodes.contains(address)) address = debugger.completeObject(address);
        if (auto it = nodes.find(address); it != nodes.end()) return it->second;
        throw Error{ L"No live tracked WinUI object at " + hex(address) };
    }

    void Snapshot::inspect(Node& node)
    {
        // The last source for a descriptor wins in DependencyObject::effective.
        // Keep the other layers in the output as well as the effective value.
        auto values = debugger.find(node.object, L"m_values");
        if (!values) return;
        constexpr std::wstring_view layers[]{ L"Inherited", L"Style", L"Template", L"Local", L"Animation", L"Coercion" };
        auto maps = debugger.array(values);
        if (maps.size() != std::size(layers)) throw Error{ L"Unknown DependencyObject property sources" };
        auto property = debugger.type(L"mux::runtime::Property");
        for (size_t layer = 0; layer < maps.size(); ++layer)
        {
            std::vector<Value> pairs;
            try
            {
                pairs = debugger.entries(maps[layer]);
            }
            catch (Error const& error)
            {
                if (error.result == E_ABORT) throw;
                node.properties[std::format(L"Read error [{}]", layers[layer])] = error.message;
                ++missing;
                continue;
            }
            for (auto const& pair : pairs)
            {
                auto full = hex(pair.address);
                std::wstring value;
                try
                {
                    Value key{ debugger.ptr(pair, L"first"), property };
                    auto owner = debugger.view(debugger.field(key, L"owner"));
                    full = owner + L"." + debugger.view(debugger.field(key, L"name"));
                    value = edgeValue(debugger, debugger.ptr(pair, L"second.m_handle"));
                }
                catch (Error const& error)
                {
                    if (error.result == E_ABORT) throw;
                    value = L"<" + error.message + L">";
                    ++missing;
                }
                node.properties[std::format(L"{} [{}]", full, layers[layer])] = value;
                node.properties[full] = value;
            }
        }
    }

    void threads(Debugger& debugger, std::string_view)
    {
        Snapshot snapshot(debugger);
        struct Counts { unsigned objects{}, visuals{}, detached{}; std::vector<Address> roots; };
        std::map<DWORD, Counts> counts;
        for (auto const& [address, node] : snapshot.nodes)
        {
            auto& thread = counts[node.thread];
            ++thread.objects;
            if (!node.visual) continue;
            ++thread.visuals;
            if (node.detached || !node.root) ++thread.detached;
            else if (!node.parent) thread.roots.push_back(address);
        }

        ULONG current{};
        debugger.system->GetCurrentThreadSystemId(&current);
        for (auto const& [id, entry] : counts)
        {
            debugger.print(std::format(L"{} TID {:#x}  {} tracked  {} visuals  {} detached\n",
                id == current ? L"*" : L" ", id, entry.objects, entry.visuals, entry.detached));
            for (auto address : entry.roots)
                debugger.print(std::format(L"    {}  {}\n", hex(address), snapshot.nodes.at(address).name));
        }
        debugger.print(std::format(L"{} WinUI tracker threads, {} incomplete records.\n", counts.size(), snapshot.missing));
    }

    void element(Debugger& debugger, std::string_view args)
    {
        Snapshot snapshot(debugger);
        auto& node = snapshot.get(number(args));
        debugger.print(std::format(L"{}  {}  TID {:#x}  Lifetime {}\n",
            node.name, hex(node.object.address), node.thread, hex(node.lifetime.address)));
        if (node.visual)
        {
            auto const& b = node.bounds;
            debugger.print(std::format(L"  parent {}  root weak ref {}  bounds ({}, {}, {}, {})  detached {}\n",
                hex(node.parent), hex(node.root), b.x, b.y, b.width, b.height, node.detached));
            for (auto child : node.children)
                debugger.print(std::format(L"  child {}  {}\n", hex(child), snapshot.nodes.at(child).name));
        }
        for (auto field : { L"m_incoming", L"m_sources", L"m_expected" })
            debugger.print(std::format(L"  {} = {}\n", field, debugger.read<ULONG>(debugger.field(node.lifetime, field).address)));
        snapshot.inspect(node);
        for (auto const& [property, value] : node.properties)
            debugger.print(std::format(L"  {} = {}\n", property, value));
        if (auto events = debugger.find(node.object, L"m_events"))
        {
            auto type = debugger.type(L"winrt::Microsoft::UI::Xaml::implementation::DependencyObject::EventBase");
            for (auto const& pair : debugger.entries(events))
            {
                Value event{ debugger.ptr(pair, L"second"), type };
                debugger.print(std::format(L"  event {}  token {}\n", debugger.view(debugger.field(event, L"name")),
                    debugger.read<int64_t>(debugger.field(pair, L"first").address)));
            }
        }
    }

    void classes(Debugger& debugger, std::string_view args)
    {
        debugger.attach();
        auto property = debugger.type(L"mux::runtime::Property");
        auto printProperty = [&](Address address)
        {
            Value key{ address, property };
            auto owner = debugger.view(debugger.field(key, L"owner"));
            auto name = debugger.view(debugger.field(key, L"name"));
            auto id = debugger.read<USHORT>(debugger.field(key, L"xbfProperty").address);
            debugger.print(std::format(L"  {}.{}  XBF property {}  {}\n", owner, name, id, hex(address)));
        };
        if (args == "-1")
        {
            // Runtime registrations are grouped by custom owner name. There is
            // no second, mutable class index table in the new implementation.
            auto registrations = debugger.global(L"mux::runtime::`anonymous namespace'::identifiers");
            auto entries = debugger.entries(debugger.field(registrations, L"registered"));
            for (auto const& pair : entries) printProperty(debugger.ptr(pair, L"first"));
            debugger.print(std::format(L"{} custom property registrations.\n", entries.size()));
            return;
        }
        auto id = args.empty() ? 0 : number(args, 10);
        if (id > UINT16_MAX) throw Error{ L"XBF ID out of range", E_INVALIDARG };
        std::set<std::wstring> selected;
        for (auto const& factory : debugger.array(debugger.global(L"mux::runtime::factories")))
        {
            auto key = debugger.read<USHORT>(debugger.field(factory, L"xbfType").address);
            if (!args.empty() && id != key) continue;
            auto name = debugger.view(debugger.field(factory, L"name"));
            selected.insert(name);
            debugger.print(std::format(L"{}  {}  factory {}\n", key, name, hex(debugger.ptr(factory, L"create"))));
        }
        if (args.empty()) return;
        auto values = debugger.global(L"mux::runtime::properties");
        auto data = debugger.ptr(values, L"_Mydata");
        auto count = debugger.ptr(values, L"_Mysize");
        if (count > 65536) throw Error{ L"Invalid property count" };
        size_t printed{};
        for (size_t i = 0; i < count; ++i)
        {
            Value descriptor{ debugger.pointer(data + i * debugger.width), property };
            auto owner = debugger.read<USHORT>(debugger.field(descriptor, L"xbfOwner").address);
            if (owner == id || selected.contains(debugger.view(debugger.field(descriptor, L"owner"))))
            {
                printProperty(descriptor.address);
                ++printed;
            }
        }
        if (selected.empty() && !printed) debugger.print(L"No matching XBF type or property owner.\n");
    }

    void managed(Debugger& debugger, std::string_view args)
    {
        auto address = number(args);
        auto table = debugger.pointer(address);
        debugger.print(std::format(L"{}  first word {}  {}\n", hex(address), hex(table), debugger.symbol(table, true)));
        Snapshot snapshot(debugger);
        size_t matched{};
        for (auto const& [object, node] : snapshot.nodes)
        {
            try
            {
                auto edges = debugger.field(node.lifetime, L"m_edges");
                for (auto const& pair : debugger.entries(edges))
                {
                    auto token = debugger.ptr(pair, L"first");
                    auto target = debugger.ptr(edgeFor(debugger, token), L"managed");
                    if (!target || (target != address && address != object && address != node.lifetime.address)) continue;
                    debugger.print(std::format(L"  {} {}  tracker handle {} -> IReferenceTrackerTarget {}  {}\n",
                        node.name, hex(object), hex(token), hex(target), debugger.className(target)));
                    ++matched;
                }
            }
            catch (Error const& error)
            {
                if (error.result == E_ABORT) throw;
                ++snapshot.missing;
            }
        }
        debugger.print(std::format(L"{} managed edges, {} incomplete records.\n", matched, snapshot.missing));
        if (!matched)
            debugger.print(L"For a GC heap address use !sos.dumpobj " + hex(address) + L" with the matching CLR DAC.\n");
    }
}

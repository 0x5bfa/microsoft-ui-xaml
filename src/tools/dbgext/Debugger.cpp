// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Debugger.h"
#include <charconv>

namespace mux::diagnostics
{
    void check(HRESULT result, std::wstring_view operation)
    {
        if (FAILED(result)) throw Error{ std::wstring(operation), result };
    }

    std::wstring hex(Address value) { return std::format(L"0x{:x}", value); }

    Address number(std::string_view text, unsigned radix)
    {
        if (text.starts_with("0x") || text.starts_with("0X"))
        {
            text.remove_prefix(2);
            radix = 16;
        }
        std::string input(text);
        std::erase(input, '`');
        Address result{};
        auto end = input.data() + input.size();
        auto parsed = std::from_chars(input.data(), end, result, radix);
        if (parsed.ec != std::errc{} || parsed.ptr != end)
            throw Error{ L"Expected a number. Addresses are hexadecimal, counts and XBF IDs are decimal.", E_INVALIDARG };
        return result;
    }

    std::wstring nameOf(IDebugHostSymbol* symbol)
    {
        BSTR value{};
        if (FAILED(symbol->GetName(&value)) || !value) return {};
        std::wstring name(value, SysStringLen(value));
        SysFreeString(value);
        return name;
    }

    Address sizeOf(Type const& type)
    {
        Address size{};
        check(type->GetSize(&size), L"Cannot read PDB type size");
        if (!size) throw Error{ L"Zero-sized PDB type" };
        return size;
    }

    Type elementType(Type const& type)
    {
        Type result;
        check(type->GetBaseType(&result), L"Expected a pointer or array type");
        return result;
    }

    Debugger::Debugger(IDebugClient* source) : client(source)
    {
        check(client.As(&control), L"IDebugControl4");
        check(client.As(&memory), L"IDebugDataSpaces");
        check(client.As(&symbols), L"IDebugSymbols3");
        check(client.As(&system), L"IDebugSystemObjects");
        auto wide = control->IsPointer64Bit();
        check(wide, L"Unable to determine target pointer size");
        width = wide == S_OK ? 8 : 4;
    }

    void Debugger::attach()
    {
        if (runtime) return;
        ComPtr<IHostDataModelAccess> access;
        check(client.As(&access), L"Use WinDbg with the debugger data model");
        check(access->GetDataModel(&manager, &host), L"Cannot access the debugger data model");
        ComPtr<IDebugHostSymbols> provider;
        check(host.As(&provider), L"IDebugHostSymbols");

        for (auto name : { L"WinUI_Candidate", L"Microsoft_UI_Xaml", L"WinUI.Candidate", L"Microsoft.UI.Xaml" })
        {
            if (FAILED(symbols->GetModuleByModuleNameWide(name, 0, nullptr, &image))) continue;
            ComPtr<IDebugHostModule> candidate;
            if (FAILED(provider->FindModuleByLocation(USE_CURRENT_HOST_CONTEXT, Location(image), &candidate))) continue;
            Type graph;
            if (SUCCEEDED(candidate->FindTypeByName(L"mux::runtime::Graph", &graph)))
            {
                module = name;
                runtime = candidate;
                return;
            }
        }
        throw Error{ L"Load WinUI.Candidate.dll or Microsoft.UI.Xaml.dll and its matching private PDB (mux::runtime::Graph)." };
    }

    void Debugger::print(std::wstring_view output)
    {
        while (!output.empty())
        {
            auto count = std::min<size_t>(output.size(), 2048);
            if (IS_HIGH_SURROGATE(output[count - 1]) && output.size() > count) --count;
            check(control->OutputWide(DEBUG_OUTPUT_NORMAL, L"%.*s", static_cast<int>(count), output.data()), L"WinDbg output");
            output.remove_prefix(count);
        }
    }

    void Debugger::interrupt()
    {
        if (control->GetInterrupt() == S_OK) throw Error{ L"Interrupted", E_ABORT };
    }

    void Debugger::read(Address address, void* buffer, ULONG bytes)
    {
        if (!remaining) throw Error{ L"Target read limit exceeded", E_ABORT };
        if ((--remaining & 255) == 0) interrupt();
        ULONG actual{};
        if (!address || address + bytes < address ||
            FAILED(memory->ReadVirtual(address, buffer, bytes, &actual)) || actual != bytes)
            throw Error{ L"Missing target memory at " + hex(address) };
    }

    Address Debugger::pointer(Address address)
    {
        return width == 8 ? read<Address>(address) : read<ULONG>(address);
    }

    std::wstring Debugger::text(Address address, size_t length)
    {
        if (!length) return {};
        std::wstring result(std::min<size_t>(length, 4096), L'\0');
        read(address, result.data(), static_cast<ULONG>(result.size() * sizeof(wchar_t)));
        if (length > result.size()) result += L"...";
        return result;
    }

    std::wstring Debugger::terminated(Address address)
    {
        std::wstring result;
        for (unsigned i = 0; i != 4096 && address; ++i)
        {
            auto ch = read<wchar_t>(address + 2 * i);
            if (!ch) break;
            result += ch;
        }
        return result;
    }

    std::wstring Debugger::view(Value value)
    {
        return text(ptr(value, L"_Mydata"), ptr(value, L"_Mysize"));
    }

    std::wstring Debugger::symbol(Address address, bool exact)
    {
        wchar_t buffer[4096]{};
        Address delta{};
        if (symbols->GetNameByOffsetWide(address, buffer, ARRAYSIZE(buffer), nullptr, &delta) != S_OK ||
            (delta && exact)) return hex(address);
        return delta ? std::wstring(buffer) + L"+" + hex(delta) : buffer;
    }

    std::wstring Debugger::className(Address object)
    {
        auto table = pointer(object);
        auto [it, fresh] = classes.try_emplace(table);
        if (fresh)
        {
            auto value = symbol(table, true);
            auto mark = value.find(L"::`vftable'");
            if (mark != std::wstring::npos)
            {
                value.resize(mark);
                if (auto bang = value.find(L'!'); bang != std::wstring::npos) value.erase(0, bang + 1);
            }
            it->second = value;
        }
        return it->second;
    }

    Address Debugger::completeObject(Address object)
    {
        // MSVC stores the offset of a secondary interface in the complete
        // object locator immediately preceding its vtable (x86 and x64).
        auto locator = pointer(pointer(object) - width);
        if (read<ULONG>(locator) > 1) throw Error{ L"No MSVC RTTI for " + hex(object) };
        auto delta = read<ULONG>(locator + 4);
        if (delta > object || delta > 0x100000) throw Error{ L"Invalid interface offset" };
        return object - delta;
    }

    Type Debugger::type(std::wstring const& name)
    {
        auto& result = types[name];
        if (!result) check(runtime->FindTypeByName(name.c_str(), &result), L"Cannot find PDB type " + name);
        return result;
    }

    Value Debugger::global(std::wstring const& name)
    {
        ComPtr<IDebugHostSymbol> symbol;
        if (FAILED(runtime->FindSymbolByName(name.c_str(), &symbol)))
        {
            auto pattern = name;
            if (auto pos = pattern.find(L"`anonymous namespace'"); pos != std::wstring::npos)
                pattern.replace(pos, std::wstring_view(L"`anonymous namespace'").size(), L"*");
            auto address = match(pattern);
            check(runtime->FindSymbolByRVA(address - image, symbol.ReleaseAndGetAddressOf()), L"Cannot find symbol " + name);
        }
        ComPtr<IDebugHostData> data;
        check(symbol.As(&data), L"Expected a data symbol");
        Location location;
        check(data->GetLocation(&location), L"Missing global address");
        Type type;
        check(data->GetType(&type), L"Missing global type");
        return { location.Offset, type };
    }

    Address Debugger::match(std::wstring const& pattern)
    {
        Address handle{};
        check(symbols->StartSymbolMatchWide((module + L"!" + pattern).c_str(), &handle), L"Cannot enumerate symbols");
        Address address{};
        wchar_t name[2048]{};
        auto hr = symbols->GetNextSymbolMatchWide(handle, name, ARRAYSIZE(name), nullptr, &address);
        symbols->EndSymbolMatch(handle);
        if (hr != S_OK || !address) throw Error{ L"No symbol matching " + pattern };
        return address;
    }

    Value Debugger::offset(Type const& type, std::wstring const& member, unsigned depth)
    {
        if (depth > 96) throw Error{ L"Invalid PDB inheritance depth" };
        auto key = std::make_pair(nameOf(type.Get()), member);
        if (auto it = offsets.find(key); it != offsets.end()) return it->second;

        Value result;
        ComPtr<IDebugHostSymbolEnumerator> fields;
        ComPtr<IDebugHostSymbol> child;
        if (SUCCEEDED(type->EnumerateChildren(SymbolField, member.c_str(), &fields)) &&
            fields->GetNext(&child) == S_OK)
        {
            ComPtr<IDebugHostField> field;
            if (SUCCEEDED(child.As(&field)) && SUCCEEDED(field->GetOffset(&result.address)))
                check(field->GetType(&result.type), L"Missing field type for " + member);
        }
        if (!result)
        {
            // A projected implementation may have several C++/WinRT interface
            // subobjects before the base which actually declares this field.
            ComPtr<IDebugHostSymbolEnumerator> bases;
            if (SUCCEEDED(type->EnumerateChildren(SymbolBaseClass, nullptr, &bases)))
            {
                while (bases->GetNext(child.ReleaseAndGetAddressOf()) == S_OK)
                {
                    ComPtr<IDebugHostBaseClass> base;
                    Type parent;
                    Address displacement{};
                    if (FAILED(child.As(&base)) || FAILED(base->GetType(&parent)) ||
                        FAILED(base->GetOffset(&displacement))) continue;
                    result = offset(parent, member, depth + 1);
                    if (result)
                    {
                        result.address += displacement;
                        break;
                    }
                }
            }
        }
        offsets.emplace(std::move(key), result);
        return result;
    }

    Value Debugger::find(Value const& value, std::wstring const& member)
    {
        auto result = offset(value.type, member, 0);
        if (result) result.address += value.address;
        return result;
    }

    Value Debugger::field(Value const& value, std::wstring const& path)
    {
        auto result = value;
        size_t start{};
        for (;;)
        {
            auto end = path.find(L'.', start);
            auto name = path.substr(start, end - start);
            auto next = find(result, name);
            if (!next) throw Error{ L"Missing field " + nameOf(result.type.Get()) + L"::" + name };
            result = next;
            if (end == std::wstring::npos) return result;
            start = end + 1;
        }
    }

    Address Debugger::ptr(Value const& value, std::wstring const& path)
    {
        return pointer(field(value, path).address);
    }

    std::vector<Value> Debugger::entries(Value const& map)
    {
        // Follow MSVC's sentinel tree in key order. Resolve the pair type,
        // field offsets and node layout from the target, including debug STL.
        auto data = field(map, L"_Mypair._Myval2");
        auto count = ptr(data, L"_Mysize");
        if (!count) return {};
        if (count > 262144) throw Error{ L"Map entry limit exceeded at " + hex(map.address) };
        auto head = field(data, L"_Myhead");
        auto sentinel = pointer(head.address);
        auto node = elementType(head.type);
        auto left = field({ 0, node }, L"_Left").address;
        auto right = field({ 0, node }, L"_Right").address;
        auto parent = field({ 0, node }, L"_Parent").address;
        auto value = field({ 0, node }, L"_Myval");
        std::vector<Value> result;
        std::vector<Address> stack;
        auto cursor = pointer(sentinel + parent);
        while (cursor != sentinel || !stack.empty())
        {
            while (cursor != sentinel)
            {
                if (!cursor || stack.size() >= 128 || stack.size() + result.size() >= count)
                    throw Error{ L"Invalid map links at " + hex(map.address) };
                stack.push_back(cursor);
                cursor = pointer(cursor + left);
            }
            cursor = stack.back();
            stack.pop_back();
            result.push_back({ cursor + value.address, value.type });
            cursor = pointer(cursor + right);
        }
        if (result.size() != count) throw Error{ L"Incomplete map at " + hex(map.address) };
        return result;
    }

    std::vector<Value> Debugger::array(Value const& values)
    {
        auto element = elementType(values.type);
        auto stride = sizeOf(element);
        auto bytes = sizeOf(values.type);
        if (bytes % stride || bytes / stride > 65536) throw Error{ L"Invalid array size" };
        std::vector<Value> result;
        for (Address i = 0; i < bytes; i += stride) result.push_back({ values.address + i, element });
        return result;
    }
}

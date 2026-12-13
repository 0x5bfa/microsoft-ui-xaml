// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#define NOMINMAX
#include <windows.h>
#include <dbgeng.h>
#include <new> // DbgModel.h uses std::bad_alloc in ConvertException.
#include <dbgmodel.h>
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mux::diagnostics
{
    using Microsoft::WRL::ComPtr;
    using Address = ULONG64;
    using Type = ComPtr<IDebugHostType>;

    struct Error
    {
        std::wstring message;
        HRESULT result{ E_FAIL };
    };

    void check(HRESULT result, std::wstring_view operation);
    std::wstring hex(Address address);
    Address number(std::string_view text, unsigned radix = 16);
    std::wstring nameOf(IDebugHostSymbol* symbol);
    Address sizeOf(Type const& type);
    Type elementType(Type const& type);

    struct Value
    {
        Address address{};
        Type type;
        explicit operator bool() const { return type.Get() != nullptr; }
    };

    // Each command owns its symbol cache. Never retain a layout or a target
    // pointer across a process switch, module reload or debugger resume.
    struct Debugger
    {
        explicit Debugger(IDebugClient* client);
        void attach();
        void print(std::wstring_view output);
        void interrupt();
        void read(Address address, void* buffer, ULONG bytes);

        template<class T>
        T read(Address address)
        {
            T result{};
            read(address, &result, sizeof(result));
            return result;
        }

        Address pointer(Address address);
        std::wstring text(Address address, size_t length);
        std::wstring terminated(Address address);
        std::wstring view(Value value);
        std::wstring symbol(Address address, bool exact = false);
        std::wstring className(Address object);
        Address completeObject(Address object);
        Type type(std::wstring const& name);
        Value global(std::wstring const& name);
        Address match(std::wstring const& pattern);
        Value find(Value const& value, std::wstring const& member);
        Value field(Value const& value, std::wstring const& path);
        Address ptr(Value const& value, std::wstring const& path);
        std::vector<Value> entries(Value const& map);
        std::vector<Value> array(Value const& values);
        void stack(bool compact = false);
        void versions();

        ComPtr<IDebugClient> client;
        ComPtr<IDebugControl4> control;
        ComPtr<IDebugSymbols3> symbols;
        ComPtr<IDebugDataSpaces> memory;
        ComPtr<IDebugSystemObjects> system;
        unsigned width{};
        Address image{};
        std::wstring module;

    private:
        ComPtr<IDataModelManager> manager;
        ComPtr<IDebugHost> host;
        ComPtr<IDebugHostModule> runtime;
        std::map<std::wstring, Type> types;
        std::map<Address, std::wstring> classes;
        std::map<std::pair<std::wstring, std::wstring>, Value> offsets;
        Value offset(Type const& type, std::wstring const& member, unsigned depth);
        size_t remaining{ 4'000'000 };
    };

    void threads(Debugger&, std::string_view args);
    void element(Debugger&, std::string_view args);
    void classes(Debugger&, std::string_view args);
    void managed(Debugger&, std::string_view args);
    void triage(Debugger&, std::string_view args, bool stowedOnly);
    void explore(Debugger&, std::string_view args, bool html);
}

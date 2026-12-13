// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Debugger.h"

extern "C" HRESULT CALLBACK DebugExtensionInitialize(PULONG version, PULONG flags) noexcept
{
    if (!version || !flags) return E_POINTER;
    *version = DEBUG_EXTENSION_VERSION(1, 0);
    *flags = 0;
    return S_OK;
}

namespace mux::diagnostics
{
    using Command = void (*)(Debugger&, std::string_view);

    static HRESULT run(IDebugClient* client, PCSTR input, Command command) noexcept
    {
        if (!client) return E_POINTER;
        try
        {
            std::string_view args = input ? input : "";
            constexpr auto spaces = " \t\r\n";
            auto first = args.find_first_not_of(spaces);
            if (first == args.npos) args = {};
            else args = args.substr(first, args.find_last_not_of(spaces) - first + 1);
            Debugger debugger(client);
            command(debugger, args);
            return S_OK;
        }
        catch (Error const& error)
        {
            ComPtr<IDebugControl4> output;
            if (SUCCEEDED(client->QueryInterface(IID_PPV_ARGS(&output))))
                output->OutputWide(DEBUG_OUTPUT_ERROR, L"WinUI: %s (0x%08x)\n", error.message.c_str(),
                    static_cast<unsigned>(error.result));
            return error.result;
        }
        catch (std::bad_alloc const&) { return E_OUTOFMEMORY; }
        catch (...) { return E_UNEXPECTED; }
    }

    static void tools(Debugger& debugger, std::string_view args)
    {
        if (args == "versions") debugger.versions();
        else if (args == "stack") debugger.stack(true);
        else if (args == "error") triage(debugger, "thread", true);
        else debugger.print(
            L"WinUI diagnostics (hex addresses, decimal counts and XBF IDs)\n"
            L"  !xamlthreads                     Tracker threads and attached roots\n"
            L"  !xamlelement <address>           Layout, parent, children, DP layers and events\n"
            L"  !xamlclass [id|-1]               Factories, XBF owner or custom registrations\n"
            L"  !xamlclrobj <address>            Managed tracker target or native owner\n"
            L"  !xamltriage [count]              Last exception, saved stacks, versions and stack\n"
            L"  !xamlstowed [count]              SE01/SE02 stacks or current thread COM error\n"
            L"  !xamlsploredumper [true] [root]  Text and JSON, or just JSON with true\n"
            L"  !xamlsplore [root]               Write an interactive local HTML snapshot\n"
            L"  !xamltools [versions|stack|error]\n");
    }

    extern "C" HRESULT CALLBACK xamlthreads(IDebugClient* client, PCSTR args) noexcept
    {
        return run(client, args, threads);
    }

    extern "C" HRESULT CALLBACK xamlelement(IDebugClient* client, PCSTR args) noexcept
    {
        return run(client, args, element);
    }

    extern "C" HRESULT CALLBACK xamlclass(IDebugClient* client, PCSTR args) noexcept
    {
        return run(client, args, classes);
    }

    extern "C" HRESULT CALLBACK xamlclrobj(IDebugClient* client, PCSTR args) noexcept
    {
        return run(client, args, managed);
    }

    extern "C" HRESULT CALLBACK xamltriage(IDebugClient* client, PCSTR args) noexcept
    {
        return run(client, args, [](auto& d, auto input) { triage(d, input, false); });
    }

    extern "C" HRESULT CALLBACK xamlstowed(IDebugClient* client, PCSTR args) noexcept
    {
        return run(client, args, [](auto& d, auto input) { triage(d, input, true); });
    }

    extern "C" HRESULT CALLBACK xamltools(IDebugClient* client, PCSTR args) noexcept
    {
        return run(client, args, tools);
    }

    extern "C" HRESULT CALLBACK xamlsplore(IDebugClient* client, PCSTR args) noexcept
    {
        return run(client, args, [](auto& d, auto input) { explore(d, input, true); });
    }

    extern "C" HRESULT CALLBACK xamlsploredumper(IDebugClient* client, PCSTR args) noexcept
    {
        return run(client, args, [](auto& d, auto input) { explore(d, input, false); });
    }
}

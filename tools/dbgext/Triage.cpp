// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Debugger.h"

namespace mux::diagnostics
{
    namespace
    {
        void frames(Debugger& debugger, Address trace, ULONG count, ULONG word)
        {
            if (!count || !trace) return;
            if (word != 4 && word != 8) throw Error{ L"Invalid stack word size" };
            for (ULONG i = 0; i < std::min(count, 256UL); ++i)
            {
                auto slot = trace + word * i;
                auto ip = word == 4 ? debugger.read<ULONG>(slot) : debugger.read<Address>(slot);
                debugger.print(std::format(L"    {:02}  {}  {}\n", i, hex(ip), debugger.symbol(ip)));
            }
            if (count > 256) debugger.print(L"    ... stack truncated at 256 frames\n");
        }

        // The SE01/SE02 wire layout depends on the pointer width of the
        // debuggee. Do not cast dump records to the extension's native layout.
        void stowed(Debugger& debugger, Address address, unsigned depth)
        {
            auto size = debugger.read<ULONG>(address);
            auto version = debugger.read<ULONG>(address + 4);
            auto width = debugger.width;
            auto baseSize = 24 + 2 * width;
            if ((version != 0x53453031 && version != 0x53453032) || size < baseSize)
                throw Error{ L"Unknown stowed exception header at " + hex(address) };

            auto code = debugger.read<ULONG>(address + 8);
            auto flags = debugger.read<ULONG>(address + 12);
            debugger.print(std::format(L"  {}  SE0{}  HRESULT {:#010x}  TID {:#x}\n",
                hex(address), version & 0xf, code, flags >> 2));
            auto payload = debugger.pointer(address + 16);
            if ((flags & 3) == 2)
                debugger.print(L"    " + debugger.terminated(payload) + L"\n");
            else if ((flags & 3) == 1)
            {
                debugger.print(L"    " + debugger.symbol(payload) + L"\n");
                auto word = debugger.read<ULONG>(address + 16 + width);
                auto count = debugger.read<ULONG>(address + 20 + width);
                frames(debugger, debugger.pointer(address + 24 + width), count, word);
            }
            if (version != 0x53453032 || size < baseSize + 2 * width) return;
            auto kind = debugger.read<ULONG>(address + baseSize);
            if (!kind) return;
            auto nested = debugger.pointer(address + baseSize + width);
            debugger.print(std::format(L"    nested {:#x}  {}\n", kind, hex(nested)));
            if (nested && kind == 0x574f5453 && depth < 8) stowed(debugger, nested, depth + 1);
            else if (nested && kind == 0x45323357)
                debugger.print(std::format(L"    Win32 exception {:#010x}\n", debugger.read<ULONG>(nested)));
            else if (nested && kind == 0x314f454c)
                debugger.print(L"    Language exception: " + debugger.className(nested) + L"\n");
        }

        ULONG fieldOffset(Debugger& debugger, PCWSTR module, PCWSTR name, PCWSTR member)
        {
            Address base{};
            ULONG type{}, offset{};
            check(debugger.symbols->GetModuleByModuleNameWide(module, 0, nullptr, &base), module);
            check(debugger.symbols->GetTypeIdWide(base, name, &type), name);
            check(debugger.symbols->GetFieldOffsetWide(base, type, member, &offset), member);
            return offset;
        }

        void threadError(Debugger& debugger)
        {
            Address teb{};
            check(debugger.system->GetCurrentThreadTeb(&teb), L"Thread environment block unavailable");
            auto tls = debugger.pointer(teb + fieldOffset(debugger, L"ntdll", L"_TEB", L"ReservedForOle"));
            auto error = tls ? debugger.pointer(tls + fieldOffset(debugger, L"combase", L"SOleTlsData", L"punkError")) : 0;
            debugger.print(L"Current thread COM error: " + hex(error) + L"\n");
            if (!error) return;
            auto name = debugger.className(error);
            debugger.print(L"  " + name + L"\n");
            auto base = debugger.completeObject(error);
            auto count = fieldOffset(debugger, L"combase", name.c_str(), L"_cStackBackTrace");
            auto trace = fieldOffset(debugger, L"combase", name.c_str(), L"_ppvStackBackTrace");
            frames(debugger, debugger.pointer(base + trace), debugger.read<ULONG>(base + count), debugger.width);
        }
    }

    void Debugger::stack(bool compact)
    {
        DEBUG_STACK_FRAME frames[128]{};
        ULONG count{};
        check(control->GetStackTrace(0, 0, 0, frames, ARRAYSIZE(frames), &count), L"Stack trace unavailable");
        for (ULONG i = 0; i < count; ++i)
        {
            auto ip = frames[i].InstructionOffset;
            auto name = symbol(ip);
            if (compact && (name.find(L"!winrt::impl::") != std::wstring::npos ||
                name.find(L"!std::") != std::wstring::npos || name.starts_with(L"combase!"))) continue;
            print(std::format(L"  {:02}  {}  {}\n", i, hex(ip), name));
        }
    }

    void Debugger::versions()
    {
        for (auto name : { L"WinUI_Candidate", L"Microsoft_UI_Xaml", L"Microsoft_UI_Composition",
            L"Microsoft_WindowsAppRuntime", L"combase", L"coreclr", L"clr" })
        {
            Address base{};
            ULONG index{};
            if (FAILED(symbols->GetModuleByModuleNameWide(name, 0, &index, &base))) continue;
            VS_FIXEDFILEINFO info{};
            auto result = symbols->GetModuleVersionInformationWide(index, base, L"\\", &info, sizeof(info), nullptr);
            auto version = SUCCEEDED(result) ? std::format(L"{}.{}.{}.{}", HIWORD(info.dwFileVersionMS),
                LOWORD(info.dwFileVersionMS), HIWORD(info.dwFileVersionLS), LOWORD(info.dwFileVersionLS)) : L"(no version)";
            print(std::format(L"{}  {}  {}\n", hex(base), name, version));
        }
    }

    void triage(Debugger& debugger, std::string_view args, bool stowedOnly)
    {
        if (args == "thread" && stowedOnly)
        {
            threadError(debugger);
            return;
        }
        auto limit = args.empty() ? 64 : std::min<Address>(number(args, 10), 256);
        ULONG type{}, process{}, thread{}, used{};
        DEBUG_LAST_EVENT_INFO_EXCEPTION event{};
        auto result = debugger.control->GetLastEventInformation(&type, &process, &thread, &event,
            sizeof(event), &used, nullptr, 0, nullptr);
        if (SUCCEEDED(result) && type == DEBUG_EVENT_EXCEPTION && used >= sizeof(EXCEPTION_RECORD64))
        {
            auto const& record = event.ExceptionRecord;
            debugger.print(std::format(L"Exception {:#010x} at {}  debugger thread {}  first chance {}\n",
                record.ExceptionCode, debugger.symbol(record.ExceptionAddress), thread, event.FirstChance));
            if (record.ExceptionCode == 0xc000027b && record.NumberParameters >= 2)
            {
                auto array = record.ExceptionInformation[0];
                auto count = record.ExceptionInformation[1];
                debugger.print(std::format(L"{} stowed exceptions, showing {}.\n", count, std::min(limit, count)));
                for (Address i = 0; i < std::min(count, limit); ++i)
                {
                    try
                    {
                        stowed(debugger, debugger.pointer(array + i * debugger.width), 0);
                    }
                    catch (Error const& error)
                    {
                        if (error.result == E_ABORT) throw;
                        debugger.print(L"  " + error.message + L"\n");
                    }
                }
                if (stowedOnly) return;
            }
        }
        if (stowedOnly)
        {
            debugger.print(L"No stowed exception event. Checking the current thread.\n");
            threadError(debugger);
            return;
        }
        debugger.versions();
        debugger.print(L"Current debugger context:\n");
        debugger.stack();
    }
}

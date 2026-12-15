// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Private.Controls/MUXControlsTestHooks/MUXControlsTestHooks.mux.h"
#include "runtime/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "Microsoft.UI.Private.Controls.MUXControlsTestHooksLoggingMessageEventArgs.g.h"
#include <mutex>

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct LoggingArgs : MUXControlsTestHooksLoggingMessageEventArgsT<LoggingArgs>
    {
        LoggingArgs(hstring const& message, bool verbose) : m_message(message), m_verbose(verbose) {}
        hstring Message() const { return m_message; }
        bool IsVerboseLevel() const { return m_verbose; }

    private:
        hstring m_message;
        bool m_verbose;
    };
}

namespace
{
    using Hooks = winrt::Microsoft::UI::Private::Controls::implementation::MUXControlsTestHooks;
    using Args = winrt::Microsoft::UI::Private::Controls::implementation::LoggingArgs;
    enum class Level { Off, Info, Verbose };

    Level level(bool info, bool verbose)
    {
        return verbose ? Level::Verbose : info ? Level::Info : Level::Off;
    }

    struct Instance
    {
        winrt::weak_ref<Hooks::Object> weak;
        Hooks::Object strong{ nullptr };
        Level threshold{};
    };

    struct TraceSettings
    {
        std::mutex mutex;
        std::map<std::wstring, Level, std::less<>> debug, types;
        std::map<::IUnknown*, Instance> instances;
        Level debugDefault{}, global{};

        void update()
        {
            mux::runtime::controlTracing.store(debugDefault != Level::Off || !debug.empty(), std::memory_order_relaxed);
        }
    };

    TraceSettings& settings()
    {
        static TraceSettings value;
        return value;
    }
}

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    void MUXControlsTestHooks::SetOutputDebugStringLevelForType(hstring const& type, bool info, bool verbose)
    {
        auto& state = settings();
        std::scoped_lock lock(state.mutex);
        auto requested = level(info, verbose);
        if (type.empty())
        {
            state.debugDefault = requested;
            state.debug.clear();
        }
        else if (requested == state.debugDefault) state.debug.erase(std::wstring(type));
        else state.debug[std::wstring(type)] = requested;
        state.update();
    }

    void MUXControlsTestHooks::SetLoggingLevelForType(hstring const& type, bool info, bool verbose)
    {
        auto& state = settings();
        std::scoped_lock lock(state.mutex);
        auto requested = level(info, verbose);
        if (type.empty()) state.global = requested;
        else if (requested == Level::Off) state.types.erase(std::wstring(type));
        else state.types[std::wstring(type)] = requested;
        state.update();
    }

    void MUXControlsTestHooks::SetLoggingLevelForInstance(Object const& sender, bool info, bool verbose)
    {
        if (!sender) return SetLoggingLevelForType({}, info, verbose);
        auto identity = sender.as<::IUnknown>();
        Instance entry;
        entry.threshold = level(info, verbose);
        if (entry.threshold != Level::Off)
        {
            if (sender.try_as<::IWeakReferenceSource>()) entry.weak = sender;
            else entry.strong = sender;
        }
        auto& state = settings();
        std::scoped_lock lock(state.mutex);
        if (entry.threshold == Level::Off) state.instances.erase(identity.get());
        else state.instances.insert_or_assign(identity.get(), std::move(entry));
        state.update();
    }
}

namespace mux::runtime
{
    bool control_trace_enabled(std::wstring_view type)
    {
        if (!controlTracing.load(std::memory_order_relaxed)) return false;
        auto& state = settings();
        std::scoped_lock lock(state.mutex);
        auto debug = state.debug.find(type);
        return (debug == state.debug.end() ? state.debugDefault : debug->second) != Level::Off;
    }

    void write_control_trace(Object const& sender, std::wstring_view type, std::wstring_view method,
        bool verbose, std::wstring_view detail)
    {
        auto& state = settings();
        auto identity = sender.as<::IUnknown>();
        Level output{}, message{};
        {
            std::scoped_lock lock(state.mutex);
            auto debug = state.debug.find(type);
            output = debug == state.debug.end() ? state.debugDefault : debug->second;
            message = state.global;
            if (auto it = state.types.find(type); it != state.types.end()) message = std::max(message, it->second);
            if (auto it = state.instances.find(identity.get()); it != state.instances.end())
            {
                // A weak entry must not enable a different object allocated at the same address.
                if (it->second.strong || it->second.weak.get()) message = std::max(message, it->second.threshold);
                else
                {
                    state.instances.erase(it);
                    state.update();
                }
            }
        }
        auto requested = verbose ? Level::Verbose : Level::Info;
        bool notify = message >= requested && Hooks::messages;
        // SetOutputDebugStringLevelForType controls the producer. The event has an additional filter.
        if (output < requested) return;
        wchar_t address[32]{};
        swprintf_s(address, L"[0x%p](", static_cast<void*>(identity.get()));
        std::wstring text;
        if (method.empty()) text.append(detail).append(L"\n");
        else text.append(type).append(L"::").append(method).append(address).append(detail).append(L")\n");
        OutputDebugStringW(text.c_str());
        // Receivers can change their filters and unsubscribe synchronously.
        if (notify) Hooks::messages(sender, winrt::make<Args>(winrt::hstring(text), verbose));
    }
}

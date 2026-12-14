// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"
#include "runtime/Microsoft.UI.Xaml/ResourceManagerRequestedEventArgs/ResourceManagerRequestedEventArgs.mux.h"
#include <algorithm>

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace mux::runtime
{
    namespace
    {
        namespace mrt = winrt::Microsoft::Windows::ApplicationModel::Resources;
        using Request = winrt::Microsoft::UI::Xaml::implementation::ResourceManagerRequestedEventArgs;
        using winrt::hstring;

        struct StringKey
        {
            uint32_t id;
            wchar_t const* key;
        };

#include "runtime/Microsoft.UI.Xaml/Resources/StringIds.inc"

        mrt::IResourceManager sidecar(bool tabular)
        {
            // The unpackaged layout keeps framework PRIs beside the runtime DLL.
            // Only cache the manager. The language and application resource context can change.
            thread_local mrt::ResourceManager controls{ nullptr }, table{ nullptr };
            auto& manager = tabular ? table : controls;
            if (!manager)
            {
                std::wstring path(32768, L'\0');
                auto size = GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase), path.data(), static_cast<DWORD>(path.size()));
                if (!size || size >= path.size()) return nullptr;
                path.resize(size);
                auto separator = path.find_last_of(L'\\');
                if (separator == std::wstring::npos) return nullptr;
                path.resize(separator + 1);
                path += tabular ? L"Microsoft.UI.Xaml.Controls.Tabular.pri" : L"Microsoft.UI.Xaml.Controls.pri";
                if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return nullptr;
                manager = mrt::ResourceManager(hstring(path));
            }
            return manager;
        }

        hstring lookup(hstring const& key, std::wstring_view fallback, bool tabular)
        {
            // Ask the application first, including its ResourceManagerRequested override.
            for (bool standalone : { false, true })
            {
                try
                {
                    auto manager = standalone ? sidecar(tabular) : Request::request();
                    if (!manager) continue;
                    auto root = manager.MainResourceMap();
                    if (!root) continue;
                    auto map = root.TryGetSubtree(tabular ? L"Microsoft.UI.Xaml.Controls.Tabular/Resources" : L"Microsoft.UI.Xaml/Resources");
                    if (!map) continue;
                    auto candidate = map.TryGetValue(key);
                    if (candidate && candidate.Kind() == mrt::ResourceCandidateKind::String)
                    {
                        auto text = candidate.ValueAsString();
                        if (!text.empty()) return text;
                    }
                }
                catch (winrt::hresult_error const& error)
                {
                    // Resource managers and PRI files are optional in unpackaged hosts.
                    if (error.code() == E_OUTOFMEMORY) throw;
                }
            }
            return hstring(fallback);
        }
    }

    winrt::hstring localized_string(winrt::hstring const& key, std::wstring_view fallback)
    {
        return lookup(key, fallback, false);
    }

    winrt::hstring localized_string(uint32_t id, std::wstring_view fallback, StringTable table)
    {
        auto first = table == StringTable::Phone ? std::begin(phoneKeys) : std::begin(coreKeys);
        auto last = table == StringTable::Phone ? std::end(phoneKeys) : std::end(coreKeys);
        auto match = std::lower_bound(first, last, id, [](StringKey const& entry, uint32_t value) { return entry.id < value; });
        return match != last && match->id == id ? localized_string(match->key, fallback) : winrt::hstring(fallback);
    }

    winrt::hstring tabular_string(winrt::hstring const& key, std::wstring_view fallback)
    {
        return lookup(key, fallback, true);
    }
}

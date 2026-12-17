// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Settings.XamlOptionalChanges.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Settings::implementation
{
    bool XamlOptionalChanges::EnableChange(XamlChangeId id) { return update(id, true); }

    bool XamlOptionalChanges::DisableChange(XamlChangeId id) { return update(id, false); }

    bool XamlOptionalChanges::IsChangeEnabled(XamlChangeId id) { return (state.load() & mask(id)) != 0; }

    bool XamlOptionalChanges::IsLocked() { return (state.load() & locked) != 0; }

    bool XamlOptionalChanges::Lock() { return (state.fetch_or(locked) & locked) == 0; }

    void XamlOptionalChanges::reset_for_tests() { state.store(0); }

    bool XamlOptionalChanges::update(XamlChangeId id, bool enable)
    {
            auto bit = mask(id);
            auto before = state.load();
            for (;;)
            {
                if (before & locked)
                    throw hresult_error(E_ILLEGAL_STATE_CHANGE, L"Set XAML optional changes before Application.Start or WindowsXamlManager.InitializeForCurrentThread.");
                if (!bit) return false;
                auto after = enable ? before | bit : before & ~bit;
                if (state.compare_exchange_weak(before, after)) return true;
            }
        }
}

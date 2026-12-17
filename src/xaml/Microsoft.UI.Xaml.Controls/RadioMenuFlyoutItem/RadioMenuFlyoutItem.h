// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RadioMenuFlyoutItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RadioMenuFlyoutItem : generated::RadioMenuFlyoutItemT<RadioMenuFlyoutItem>
    {
        RadioMenuFlyoutItem();
        void invoke() override;
        void replaced(Property const&, Object const&, Object const&) override;
        std::optional<bool> check_state() override { return IsChecked(); }
    private:
        void changing_root(bool) override;
        void select();
        void forget(hstring const&);
        static thread_local std::map<hstring, weak_ref<Controls::RadioMenuFlyoutItem>> selections;
    };
}

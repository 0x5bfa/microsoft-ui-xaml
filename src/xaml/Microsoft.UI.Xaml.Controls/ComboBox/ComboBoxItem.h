// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ComboBoxItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ComboBoxItem : generated::ComboBoxItemT<ComboBoxItem>
    {
        Peer OnCreateAutomationPeer() override;
        Controls::ComboBox parent_combo();
        void update_state(bool) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
    private:
        bool touch{};
    };
}

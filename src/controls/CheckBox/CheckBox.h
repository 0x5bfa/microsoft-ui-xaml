// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CheckBox.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CheckBox : generated::CheckBoxT<CheckBox>
    {
        CheckBox();
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void update_state(bool) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void OnApplyTemplate() override;
    };
}

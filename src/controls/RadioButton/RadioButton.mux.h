// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RadioButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RadioButton : generated::RadioButtonT<RadioButton>
    {
        RadioButton();
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void update_state(bool) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void context_changed() override;
        void changing_root(bool) override;
        void invoke() override;
        void OnToggle() { IsChecked(true); }

    private:
        std::vector<Controls::RadioButton> members();
        void update_group();
    };
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.GroupItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct GroupItem : generated::GroupItemT<GroupItem>
    {
        Peer OnCreateAutomationPeer() override;
        void OnGotFocus(Xaml::RoutedEventArgs const& args) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const& args) override;
    };
}

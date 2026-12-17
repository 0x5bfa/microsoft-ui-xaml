// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ItemsRepeaterElementClearingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ItemsRepeaterElementClearingEventArgs::ItemsRepeaterElementClearingEventArgs(Xaml::UIElement const& element)
    {
            visual.set(element);
        }

    Xaml::UIElement ItemsRepeaterElementClearingEventArgs::Element() { return visual.get(); }
}

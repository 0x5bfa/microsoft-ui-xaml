// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ItemsRepeaterElementPreparedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ItemsRepeaterElementPreparedEventArgs::ItemsRepeaterElementPreparedEventArgs(Xaml::UIElement const& element, int32_t valueIndex)
    {
            visual.set(element);
            m_Index = valueIndex;
        }

    Xaml::UIElement ItemsRepeaterElementPreparedEventArgs::Element() { return visual.get(); }

    int32_t ItemsRepeaterElementPreparedEventArgs::Index() { return m_Index; }
}

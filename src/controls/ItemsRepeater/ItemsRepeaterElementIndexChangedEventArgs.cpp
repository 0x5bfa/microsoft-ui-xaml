// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ItemsRepeaterElementIndexChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ItemsRepeaterElementIndexChangedEventArgs::ItemsRepeaterElementIndexChangedEventArgs(Xaml::UIElement const& element, int32_t valueOldIndex, int32_t valueNewIndex)
    {
            visual.set(element);
            m_OldIndex = valueOldIndex;
            m_NewIndex = valueNewIndex;
        }

    Xaml::UIElement ItemsRepeaterElementIndexChangedEventArgs::Element() { return visual.get(); }

    int32_t ItemsRepeaterElementIndexChangedEventArgs::OldIndex() { return m_OldIndex; }

    int32_t ItemsRepeaterElementIndexChangedEventArgs::NewIndex() { return m_NewIndex; }
}

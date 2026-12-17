// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_COLUMNCONTROLS)
    SortIndicator::Visual SortIndicator::default_content()
    {
        if (Direction() == SortIndicatorDirection::None) return nullptr;
        Xaml::Controls::TextBlock glyph;
        glyph.Text(Direction() == SortIndicatorDirection::Ascending ? L"\u2191" : L"\u2193");
        return glyph;
    }

    void SortIndicator::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &DirectionDescriptor && applied && !Template()) template_child(default_content());
    }

    SortIndicator::Peer SortIndicator::OnCreateAutomationPeer()
    {
        return Controls::SortIndicatorAutomationPeer(self().as<Controls::SortIndicator>());
    }
#else
#include "Microsoft.UI.Private.Controls.SortIndicator.factory.g.inl"
#endif

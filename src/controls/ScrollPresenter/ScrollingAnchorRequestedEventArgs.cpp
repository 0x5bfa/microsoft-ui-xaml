// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollingAnchorRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollingAnchorRequestedEventArgs::ScrollingAnchorRequestedEventArgs(Xaml::UIElement const& root, Candidates const& values) : content(root)
        {
            candidates.set(values);
        }

    ScrollingAnchorRequestedEventArgs::Candidates ScrollingAnchorRequestedEventArgs::AnchorCandidates() { return candidates.get(); }

    Xaml::UIElement ScrollingAnchorRequestedEventArgs::AnchorElement() { return anchor.get(); }

    void ScrollingAnchorRequestedEventArgs::AnchorElement(Xaml::UIElement const& value)
    {
            if (value)
            {
                auto root = content.get();
                auto current = value;
                while (current && current != root)
                    current = Xaml::implementation::UIElement::node(current).visual_parent();
                if (!current || value.Visibility() != Xaml::Visibility::Visible)
                    throw hresult_invalid_argument(L"The anchor must be a visible descendant of the content.");
            }
            anchor.set(value);
        }
}

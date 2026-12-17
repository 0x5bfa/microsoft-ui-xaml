// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.AnchorRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    AnchorRequestedEventArgs::AnchorRequestedEventArgs(Xaml::UIElement const& root, Candidates const& values) : content(root)
        {
            candidates.set(values);
        }

    AnchorRequestedEventArgs::Candidates AnchorRequestedEventArgs::AnchorCandidates() { return candidates.get(); }

    Xaml::UIElement AnchorRequestedEventArgs::Anchor() { return anchor.get(); }

    void AnchorRequestedEventArgs::Anchor(Xaml::UIElement const& value)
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

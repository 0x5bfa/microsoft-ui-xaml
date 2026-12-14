// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "Controls.ScrollingAnchorRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollingAnchorRequestedEventArgs : mux::runtime::Tracked<ScrollingAnchorRequestedEventArgs,
        ScrollingAnchorRequestedEventArgsT<ScrollingAnchorRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Candidates = winrt::Windows::Foundation::Collections::IVector<Xaml::UIElement>;
        ScrollingAnchorRequestedEventArgs(Xaml::UIElement const& root, Candidates const& values) : content(root)
        {
            candidates.set(values);
        }

        Candidates AnchorCandidates() { return candidates.get(); }
        Xaml::UIElement AnchorElement() { return anchor.get(); }
        void AnchorElement(Xaml::UIElement const& value)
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

    private:
        weak_ref<Xaml::UIElement> content;
        mux::runtime::tracker_ref<Candidates> candidates{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> anchor{ tracking };
    };
}

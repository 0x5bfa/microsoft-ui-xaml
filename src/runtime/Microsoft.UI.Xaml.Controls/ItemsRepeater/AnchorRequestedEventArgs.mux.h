// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "Controls.AnchorRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AnchorRequestedEventArgs : mux::runtime::Tracked<AnchorRequestedEventArgs,
        AnchorRequestedEventArgsT<AnchorRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Candidates = winrt::Windows::Foundation::Collections::IVector<Xaml::UIElement>;
        AnchorRequestedEventArgs(Xaml::UIElement const& root, Candidates const& values) : content(root)
        {
            candidates.set(values);
        }

        Candidates AnchorCandidates() { return candidates.get(); }
        Xaml::UIElement Anchor() { return anchor.get(); }
        void Anchor(Xaml::UIElement const& value)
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

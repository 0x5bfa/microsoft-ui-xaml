// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.TextHighlighter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct TextHighlighter : mux::runtime::Tracked<TextHighlighter,
        generated::TextHighlighterT<TextHighlighter, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using RangesList = winrt::Windows::Foundation::Collections::IVector<Documents::TextRange>;
        using Object = mux::runtime::Object;
        RangesList Ranges();
        Object GetValue(Xaml::DependencyProperty const& key);
        void SetValue(Xaml::DependencyProperty const& key, Object const& value);
        void invalidate();
        weak_ref<Xaml::FrameworkElement> owner;
    private:
        RangesList ranges{ nullptr };
        mux::runtime::tracker_ref<Media::Brush> foreground{ tracking }, background{ tracking };
    };
}

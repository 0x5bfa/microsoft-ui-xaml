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
        RangesList Ranges()
        {
            if (!ranges)
            {
                auto list = winrt::single_threaded_observable_vector<Documents::TextRange>();
                list.VectorChanged([weak = get_weak()](auto const&, auto const&)
                {
                    if (auto self = weak.get()) self->invalidate();
                });
                ranges = list;
            }
            return ranges;
        }
        Object GetValue(Xaml::DependencyProperty const& key)
        {
            return key == ForegroundProperty() ? foreground.get() : background.get();
        }
        void SetValue(Xaml::DependencyProperty const& key, Object const& value)
        {
            auto& brush = key == ForegroundProperty() ? foreground : background;
            brush.set(value.try_as<Media::Brush>());
            invalidate();
        }
        void invalidate()
        {
            if (auto view = owner.get()) view.InvalidateMeasure();
        }
        weak_ref<Xaml::FrameworkElement> owner;
    private:
        RangesList ranges{ nullptr };
        mux::runtime::tracker_ref<Media::Brush> foreground{ tracking }, background{ tracking };
    };
}

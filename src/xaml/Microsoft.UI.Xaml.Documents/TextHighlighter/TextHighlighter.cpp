// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Documents.TextHighlighter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    TextHighlighter::RangesList TextHighlighter::Ranges()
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

    TextHighlighter::Object TextHighlighter::GetValue(Xaml::DependencyProperty const& key)
    {
            return key == ForegroundProperty() ? foreground.get() : background.get();
        }

    void TextHighlighter::SetValue(Xaml::DependencyProperty const& key, Object const& value)
    {
            auto& brush = key == ForegroundProperty() ? foreground : background;
            brush.set(value.try_as<Media::Brush>());
            invalidate();
        }

    void TextHighlighter::invalidate()
    {
            if (auto view = owner.get()) view.InvalidateMeasure();
        }
}

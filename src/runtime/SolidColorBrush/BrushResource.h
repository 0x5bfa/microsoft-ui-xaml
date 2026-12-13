// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::Media::implementation { struct SolidColorBrush; }

namespace mux::runtime
{
    // An internal brush can be created and cloned without allocating a WinRT
    // instance. Only a resource can request a new publication after final release.
    class BrushResource
    {
    public:
        using Brush = xaml::Media::SolidColorBrush;
        using Color = winrt::Windows::UI::Color;

        explicit BrushResource(Color color, double opacity = 1.0) : m_state(std::make_shared<State>(color, opacity)) {}
        static BrushResource transparent() { return BrushResource(Color{}); }
        BrushResource clone() const { return BrushResource(m_state->color, m_state->opacity); }
        Brush publish();
        bool published() const { return static_cast<bool>(m_state->current.get()); }
        Color color() const { return m_state->color; }

    private:
        friend struct winrt::Microsoft::UI::Xaml::Media::implementation::SolidColorBrush;
        struct State
        {
            State(Color color, double opacity) : color(color), opacity(opacity) {}
            Color color;
            double opacity;
            winrt::weak_ref<Brush> current;
            Brush retained{ nullptr };
        };
        std::shared_ptr<State> m_state;
    };
}

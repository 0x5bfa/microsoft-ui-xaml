// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.SolidColorBrush.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    SolidColorBrush::SolidColorBrush(winrt::Windows::UI::Color const& color) { Color(color); }

    SolidColorBrush::SolidColorBrush(std::shared_ptr<mux::runtime::BrushResource::State> const& state)
    {
            Color(state->color);
            if (state->opacity != 1.0) Opacity(state->opacity);
            m_resource = state;
        }

    void SolidColorBrush::changed(mux::runtime::Property const& property)
    {
            if (auto state = m_resource.lock())
            {
                if (&property == &ColorDescriptor) state->color = Color();
                else if (&property == &OpacityDescriptor) state->opacity = Opacity();
                else retain_publication();
            }
            Brush::changed(property);
        }

    void SolidColorBrush::retain_publication()
    {
            // Subscriptions and non-scalar state belong to this identity.
            // The brush references its internal resource weakly.
            if (auto state = m_resource.lock()) state->retained = get_strong().as<Media::SolidColorBrush>();
        }
}

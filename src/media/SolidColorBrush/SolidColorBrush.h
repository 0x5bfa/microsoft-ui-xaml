// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.SolidColorBrush.mux.g.h"
#include "BrushResource.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct SolidColorBrush : generated::SolidColorBrushT<SolidColorBrush>
    {
        SolidColorBrush() = default;
        explicit SolidColorBrush(winrt::Windows::UI::Color const& color);

        explicit SolidColorBrush(std::shared_ptr<mux::runtime::BrushResource::State> const& state);

    private:
        void changed(mux::runtime::Property const& property) override;

        void retain_publication() override;

        std::weak_ptr<mux::runtime::BrushResource::State> m_resource;
    };
}

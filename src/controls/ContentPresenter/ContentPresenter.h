// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ContentPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ContentPresenter : generated::ContentPresenterT<ContentPresenter>
    {
        Visuals children() override;
        mux::runtime::tracker_ref<Visual> presented{ tracking };
        void refresh_content();
        Xaml::Thickness inset() override;
        void paint(Surface&, Rect const&, double) override;
        Xaml::BrushTransition BackgroundTransition();
        void BackgroundTransition(Xaml::BrushTransition const& value);
        Xaml::BrushTransition backgroundTransition{ nullptr };
        virtual void OnContentTemplateChanged(Xaml::DataTemplate const&, Xaml::DataTemplate const&);
        virtual void OnContentTemplateSelectorChanged(Controls::DataTemplateSelector const&, Controls::DataTemplateSelector const&);
        void replacing(Property const& key, Object const& old, Object const& next) override;
        void replaced(Property const& key, Object const& old, Object const& next) override;
    };
}

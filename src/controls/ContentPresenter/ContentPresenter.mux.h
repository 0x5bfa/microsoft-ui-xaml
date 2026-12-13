// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ContentPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ContentPresenter : generated::ContentPresenterT<ContentPresenter>
    {
        Visuals children() override
        {
            if (auto child = presented.get()) return { child };
            return {};
        }
        mux::runtime::tracker_ref<Visual> presented{ tracking };
        void refresh_content();
        Xaml::Thickness inset() override;
        void paint(Surface&, Rect const&, double) override;
        Xaml::BrushTransition BackgroundTransition() { return backgroundTransition; }
        void BackgroundTransition(Xaml::BrushTransition const& value) { backgroundTransition = value; }
        Xaml::BrushTransition backgroundTransition{ nullptr };
        virtual void OnContentTemplateChanged(Xaml::DataTemplate const&, Xaml::DataTemplate const&) {}
        virtual void OnContentTemplateSelectorChanged(Controls::DataTemplateSelector const&, Controls::DataTemplateSelector const&) {}
        void replacing(Property const& key, Object const& old, Object const& next) override
        {
            FrameworkElement::replacing(key, old, next);
            if (&key == &ContentDescriptor && !ContentTemplate() && !ContentTemplateSelector())
                if (auto child = next.try_as<Visual>()) validate_child(child);
        }
        void replaced(Property const& key, Object const& old, Object const& next) override
        {
            FrameworkElement::replaced(key, old, next);
            if (&key == &ContentDescriptor || &key == &ContentTemplateDescriptor || &key == &ContentTemplateSelectorDescriptor)
                refresh_content();
            if (&key == &ContentTemplateDescriptor)
                overridable().OnContentTemplateChanged(old.try_as<Xaml::DataTemplate>(), next.try_as<Xaml::DataTemplate>());
            if (&key == &ContentTemplateSelectorDescriptor)
                overridable().OnContentTemplateSelectorChanged(old.try_as<Controls::DataTemplateSelector>(), next.try_as<Controls::DataTemplateSelector>());
        }
    };
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ContentControl.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ContentControl : generated::ContentControlT<ContentControl>
    {
        Visual ContentTemplateRoot() { return visual.get(); }
        Visual default_content() override { return Content().try_as<Visual>(); }
        void replaced(Property const&, Object const&, Object const&) override;
        virtual void OnContentChanged(Object const&, Object const&) {}
        virtual void OnContentTemplateChanged(Xaml::DataTemplate const&, Xaml::DataTemplate const&) {}
        virtual void OnContentTemplateSelectorChanged(Controls::DataTemplateSelector const&, Controls::DataTemplateSelector const&) {}
    };
}

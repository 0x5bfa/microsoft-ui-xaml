// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_NAVIGATIONVIEW)
    NavigationViewItemPresenter::NavigationViewItemPresenter()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Primitives::NavigationViewItemPresenter>())));
        initialize(DefaultStyleResourceUriDescriptor, Controls::implementation::bar_style_uri());
    }

    NavigationViewItemPresenter::Object NavigationViewItemPresenter::initial(Property const& key)
    {
        if (&key != &TemplateSettingsDescriptor) return ContentControl::initial(key);
        if (!settings.get()) settings.set(make<NavigationViewItemPresenterTemplateSettings>());
        return settings.get();
    }
#else
#include "Controls.Primitives.NavigationViewItemPresenter.factory.g.inl"
#endif

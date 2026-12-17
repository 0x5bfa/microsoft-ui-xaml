// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_FLYOUTBASE)
    Controls::Control Flyout::CreatePresenter()
    {
        Controls::FlyoutPresenter view;
        if (auto style = FlyoutPresenterStyle()) view.Style(style);
        view.Content(Content());
        return view;
    }

    void Flyout::replaced(Property const& property, Object const& old, Object const& next)
    {
        Primitives::implementation::FlyoutBase::replaced(property, old, next);
        if (auto view = presenter.get().try_as<Controls::FlyoutPresenter>())
        {
            if (&property == &ContentDescriptor) view.Content(Content());
            if (&property == &FlyoutPresenterStyleDescriptor) view.Style(FlyoutPresenterStyle());
        }
    }
#else
#include "Controls.Flyout.factory.g.inl"
#endif

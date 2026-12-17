// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.NavigationViewItemPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct NavigationViewItemPresenter : generated::NavigationViewItemPresenterT<NavigationViewItemPresenter>
    {
        NavigationViewItemPresenter();
        Object initial(Property const&) override;
        mux::runtime::tracker_ref<Primitives::NavigationViewItemPresenterTemplateSettings> settings{ tracking };
    };
}

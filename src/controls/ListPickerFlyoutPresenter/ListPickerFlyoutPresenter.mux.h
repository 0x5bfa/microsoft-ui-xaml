// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ListPickerFlyoutPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ListPickerFlyoutPresenter : generated::ListPickerFlyoutPresenterT<ListPickerFlyoutPresenter>
    {
        Visual default_content() override { return panel.get(); }
        mux::runtime::tracker_ref<Visual> panel{ tracking };
    };
}

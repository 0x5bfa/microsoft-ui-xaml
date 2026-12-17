// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RevealListViewItemPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RevealListViewItemPresenter : generated::RevealListViewItemPresenterT<RevealListViewItemPresenter>
    {
        bool GoToElementStateCore(hstring const& name, bool transitions) override;
    };
}

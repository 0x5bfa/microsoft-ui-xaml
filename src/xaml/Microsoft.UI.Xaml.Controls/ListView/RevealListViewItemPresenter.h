// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RevealListViewItemPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RevealListViewItemPresenter : generated::RevealListViewItemPresenterT<RevealListViewItemPresenter>
    {
        bool GoToElementStateCore(hstring const& name, bool transitions) override
        {
            using State = Media::RevealBrushState;
            if (name == L"Normal" || name == L"Selected" || name == L"Disabled")
                Media::RevealBrush::SetState(self(), State::Normal);
            else if (name == L"PointerOver" || name == L"PointerOverSelected")
                Media::RevealBrush::SetState(self(), State::PointerOver);
            else if (name == L"Pressed" || name == L"PointerOverPressed" || name == L"PressedSelected")
                Media::RevealBrush::SetState(self(), State::Pressed);
            return ListViewItemPresenter::GoToElementStateCore(name, transitions);
        }
    };
}

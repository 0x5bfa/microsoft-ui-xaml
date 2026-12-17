// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.RevealListViewItemPresenter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool RevealListViewItemPresenter::GoToElementStateCore(hstring const& name, bool transitions)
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
}

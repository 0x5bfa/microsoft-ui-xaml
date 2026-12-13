// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MenuFlyout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MenuFlyout : generated::MenuFlyoutT<MenuFlyout>
    {
        using List = winrt::Windows::Foundation::Collections::IVector<Controls::MenuFlyoutItemBase>;
        using Point = winrt::Windows::Foundation::Point;
        using FlyoutBase::ShowAt;
        List Items();
        void OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const&) override;
        void ShowAt(Xaml::UIElement const&, Point const&);
        Controls::Control CreatePresenter() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void dismissed() override;
        void refresh(Controls::MenuFlyoutPresenter const&);
        void close_chain();
        weak_ref<Controls::MenuFlyout> parentMenu;
    private:
        mux::runtime::tracker_ref<List> items{ tracking };
        weak_ref<Controls::MenuFlyoutPresenter> current;
        std::optional<Point> point;
    };
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.FlyoutBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct FlyoutBase : generated::FlyoutBaseT<FlyoutBase>
    {
        static bool DefaultAllowFocusOnInteraction() { return true; }
        Xaml::XamlRoot XamlRoot() { return root.get(); }
        void XamlRoot(Xaml::XamlRoot const& value) { root = value; }
        void ShowAt(Xaml::FrameworkElement const&);
        void ShowAt(Xaml::DependencyObject const& target, Primitives::FlyoutShowOptions const&);
        std::optional<winrt::Windows::Foundation::Point> position;
        std::optional<winrt::Windows::Foundation::Rect> exclusion;
        std::optional<Primitives::FlyoutPlacementMode> placement;
        Primitives::FlyoutShowMode mode{};
        static void ShowAttachedFlyout(Xaml::FrameworkElement const&);
        static bool DefaultShouldConstrainToRootBounds() { return true; }
        bool IsConstrainedToRootBounds() { return ShouldConstrainToRootBounds(); }
        virtual Controls::Control CreatePresenter();
        void TryInvokeKeyboardAccelerator(Input::ProcessKeyboardAcceleratorEventArgs const&);
        virtual void OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const&);
        void Hide() { close(false); }
        void close(bool force);
        virtual void dismissed() {}
        virtual bool confirm() { return false; }
        hstring xamlName;
        weak_ref<Controls::Control> presenter;
    private:
        weak_ref<Xaml::XamlRoot> root;
        bool opening{}, closing{}, detaching{}, processingAccelerators{};
    };
}

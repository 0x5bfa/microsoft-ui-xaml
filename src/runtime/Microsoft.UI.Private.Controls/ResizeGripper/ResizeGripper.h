// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.ResizeGripper.mux.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ResizeGripper : generated::ResizeGripperT<ResizeGripper>
    {
        using PointerArgs = Xaml::Input::PointerRoutedEventArgs;
        static double DefaultKeyboardIncrement() { return 8; }
        void BeginDrag();
        bool TryDrag(double);
        void EndDrag(bool);
        bool TryKeyboardStep(winrt::Windows::System::VirtualKey);
        void OnKeyDown(Xaml::Input::KeyRoutedEventArgs const&) override;
        void OnPointerPressed(PointerArgs const&) override;
        void OnPointerMoved(PointerArgs const&) override;
        void OnPointerReleased(PointerArgs const&) override;
        void OnPointerCaptureLost(PointerArgs const&) override { EndDrag(true); }
        void OnPointerCanceled(PointerArgs const&) override { EndDrag(true); }
        Peer OnCreateAutomationPeer() override;
    private:
        bool horizontal() { return DragOrientation() == Xaml::Controls::Orientation::Horizontal; }
        double coordinate(PointerArgs const&);
        double start{}, total{};
        uint32_t pointer{};
    };
}

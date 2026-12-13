// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Hosting.XamlIslandRoot.mux.g.h"
#include "runtime/DesktopWindowXamlSource/DesktopWindowXamlSource.mux.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    struct XamlIslandRoot : generated::XamlIslandRootT<XamlIslandRoot>
    {
        using Point = winrt::Windows::Foundation::Point;
        explicit XamlIslandRoot(UI::WindowId parent = {});
        ~XamlIslandRoot();
        void close();
        static Hosting::XamlIslandRoot GetIslandFromElement(Xaml::DependencyObject const&);
        Xaml::UIElement Content() { return source->Content(); }
        void Content(Xaml::UIElement const&);
        mux::runtime::Object FocusController();
        void SetScreenOffsetOverride(Point const&);
        bool TrySetFocus();
        com_ptr<DesktopWindowXamlSource> source;

    private:
        void connect_input();
        event_token navigation{}, connected{}, disconnected{};
    };
}

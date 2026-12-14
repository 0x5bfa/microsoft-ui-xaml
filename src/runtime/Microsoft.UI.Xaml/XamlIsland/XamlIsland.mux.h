// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "XamlIsland.g.h"
#include "runtime/Microsoft.UI.Xaml/XamlIsland/BackdropTarget.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/XamlIslandRoot/XamlIslandRoot.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct XamlIsland : mux::runtime::Tracked<XamlIsland, XamlIslandT<XamlIsland, BackdropTarget,
        ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        XamlIsland();
        ~XamlIsland();
        Xaml::UIElement Content();
        void Content(Xaml::UIElement const&);
        UI::Content::ContentIsland ContentIsland();
        BackdropValue SystemBackdrop();
        void SystemBackdrop(Media::SystemBackdrop const&);
        void SystemBackdrop(SystemBrush const& brush) { ContentIsland().SystemBackdrop(brush); }
        bool ShouldConstrainPopupsToWorkArea();
        void ShouldConstrainPopupsToWorkArea(bool);
        void Close();

    private:
        using Root = Hosting::implementation::XamlIslandRoot;
        com_ptr<Root> root;
        UI::Dispatching::DispatcherQueue::ShutdownStarting_revoker shutdown;
        BackdropConnection backdrop{ tracking };
        bool closing{};
    };
}

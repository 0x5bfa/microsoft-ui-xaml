// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/XamlIsland/XamlIsland.h"
#include "xaml/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    XamlIsland::XamlIsland()
    {
        auto& manager = Hosting::implementation::WindowsXamlManager::current();
        root = make_self<Root>();
        shutdown = manager.queue.ShutdownStarting(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->Close();
        });
    }

    XamlIsland::~XamlIsland()
    {
        // At final release the weak source has already been invalidated.
        try { root->close(); } catch (...) {}
    }

    Xaml::UIElement XamlIsland::Content() { return root->Content(); }
    void XamlIsland::Content(Xaml::UIElement const& value) { root->Content(value); }

    UI::Content::ContentIsland XamlIsland::ContentIsland()
    {
        root->source->check_open();
        return root->source->island;
    }

    BackdropValue XamlIsland::SystemBackdrop()
    {
        return { backdrop.value.get(), ContentIsland() };
    }

    void XamlIsland::SystemBackdrop(Media::SystemBackdrop const& value)
    {
        root->source->check_open();
        if (!closing) backdrop.set(value, get_strong().as<BackdropTarget>(), root->source->host->root);
    }

    bool XamlIsland::ShouldConstrainPopupsToWorkArea()
    {
        tracking.check_thread();
        return closing || root->source->ShouldConstrainPopupsToWorkArea();
    }

    void XamlIsland::ShouldConstrainPopupsToWorkArea(bool value)
    {
        tracking.check_thread();
        if (closing || root->source->ShouldConstrainPopupsToWorkArea() == value) return;
        root->source->ShouldConstrainPopupsToWorkArea(value);
        if (auto surface = root->source->host) surface->invalidate();
    }

    void XamlIsland::Close()
    {
        if (closing || root->source->closed) return;
        root->source->check_open();
        closing = true;
        shutdown.revoke();
        auto pin = get_strong();
        try { backdrop.set(nullptr, pin.as<BackdropTarget>(), root->source->host->root); }
        catch (...)
        {
            root->close();
            throw;
        }
        root->close();
    }

    void XamlIsland::SystemBackdrop(SystemBrush const& brush) { ContentIsland().SystemBackdrop(brush); }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include <winrt/Microsoft.UI.Xaml.Documents.h>
#include "runtime/Microsoft.UI.Xaml.Hosting/XamlIslandRoot/XamlIslandRoot.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlRootChangedEventArgs/XamlRootChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/XamlSourceFocusNavigationRequest/XamlSourceFocusNavigationRequest.mux.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    namespace
    {
        using Host = mux::runtime::Host;
        using Reason = Hosting::XamlSourceFocusNavigationReason;
        thread_local std::map<Host*, weak_ref<Hosting::XamlIslandRoot>> islands;

        Reason translate(UI::Input::FocusNavigationReason reason)
        {
            using InputReason = UI::Input::FocusNavigationReason;
            switch (reason)
            {
            case InputReason::First: return Reason::First;
            case InputReason::Last: return Reason::Last;
            case InputReason::Left: return Reason::Left;
            case InputReason::Right: return Reason::Right;
            case InputReason::Up: return Reason::Up;
            case InputReason::Down: return Reason::Down;
            case InputReason::Restore: return Reason::Restore;
            default: return Reason::Programmatic;
            }
        }
    }

    XamlIslandRoot::~XamlIslandRoot()
    {
        try { close(); } catch (...) {}
    }

    XamlIslandRoot::XamlIslandRoot(UI::WindowId parent) : source(make_self<DesktopWindowXamlSource>())
    {
        auto& manager = WindowsXamlManager::current();
        if (parent.Value)
        {
            source->Initialize(parent);
        }
        else
        {
            // A host-provided bridge will connect this island later. Share the
            // desktop source's content, scheduling and shutdown paths without
            // creating a second bridge or a hidden HWND.
            auto visual = manager.compositor.CreateContainerVisual();
            auto island = UI::Content::ContentIsland::Create(visual);
            source->island = island;
            auto surface = std::make_shared<Host>(mux::runtime::Size{});
            source->host = surface;
            surface->composition = visual;
            source->attach_island();
            manager.roots.emplace_back(source.as<Hosting::DesktopWindowXamlSource>());
        }
        islands[source->host.get()] = make_weak(get_strong().as<Hosting::XamlIslandRoot>());
    }

    void XamlIslandRoot::forget(Host* host)
    {
        islands.erase(host);
    }

    void DesktopWindowXamlSource::connect_navigation()
    {
        navigation = focus.NavigateFocusRequested([weak = get_weak()](auto const&, UI::Input::FocusNavigationRequestEventArgs const& args)
        {
            auto current = weak.get();
            if (!current || current->closed || !current->attached) return;
            auto request = args.Request();
            auto hint = request.HintRect();
            auto reason = translate(request.Reason());
            bool moved{};
            if (reason == Reason::Restore && current->host->focused.get())
                moved = current->focus.TrySetFocus();
            else
                moved = current->NavigateFocus(make<XamlSourceFocusNavigationRequest>(reason,
                    hint ? hint.Value() : mux::runtime::Rect{}, request.CorrelationId())).WasFocusMoved();
            using Result = UI::Input::FocusNavigationResult;
            args.Result(moved ? Result::Moved : Result::NotMoved);
        });
    }

    void XamlIslandRoot::Content(Xaml::UIElement const& value)
    {
        source->check_open();
        if (value && !source->bridge && source->island.LayoutDirection() == UI::Content::ContentLayoutDirection::RightToLeft)
            throw hresult_error(HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED), L"Use XAML FlowDirection for RTL content.");
        source->Content(value);
    }

    void XamlIslandRoot::close()
    {
        source->Close();
    }

    Hosting::XamlIslandRoot XamlIslandRoot::GetIslandFromElement(Xaml::DependencyObject const& element)
    {
        if (!element) throw hresult_invalid_argument();
        Xaml::XamlRoot root{ nullptr };
        if (auto visual = element.try_as<Xaml::UIElement>()) root = visual.XamlRoot();
        else if (auto text = element.try_as<Documents::TextElement>()) root = text.XamlRoot();
        if (root)
        {
            auto pos = islands.find(get_self<Xaml::implementation::XamlRoot>(root)->host);
            if (pos != islands.end()) return pos->second.get();
        }
        return nullptr;
    }

    mux::runtime::Object XamlIslandRoot::FocusController()
    {
        source->check_open();
        return source->focus;
    }

    void XamlIslandRoot::SetScreenOffsetOverride(Point const& value)
    {
        source->check_open();
        if (!std::isfinite(value.X) || !std::isfinite(value.Y) ||
            value.X < double(INT_MIN) || value.X > double(INT_MAX) ||
            value.Y < double(INT_MIN) || value.Y > double(INT_MAX)) throw hresult_invalid_argument();
        auto root = source->host->root;
        auto state = get_self<Xaml::implementation::XamlRoot>(root);
        winrt::Windows::Graphics::PointInt32 origin{ int32_t(std::round(value.X)), int32_t(std::round(value.Y)) };
        if (state->screenOrigin == origin) return;
        state->screenOrigin = origin;
        source->host->invalidate();
        state->changed(root, make<Xaml::implementation::XamlRootChangedEventArgs>());
    }

    bool XamlIslandRoot::TrySetFocus()
    {
        source->check_open();
        return source->attached && (source->focus.HasFocus() || source->focus.TrySetFocus());
    }
}

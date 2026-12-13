// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/WindowChrome/WindowChrome.mux.h"
#include "runtime/PopupHost/PopupHost.h"
#include "runtime/XamlRoot/XamlRoot.mux.h"
#include "runtime/XamlRootChangedEventArgs/XamlRootChangedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    namespace
    {
        constexpr mux::runtime::Property captionVisibility{
            L"Microsoft.UI.Xaml.WindowChrome", L"CaptionVisibility", 976, 2429, false, false, false,
            []() -> mux::runtime::Object { return box_value(Xaml::Visibility::Collapsed); },
            &mux::runtime::values_equal<Xaml::Visibility>, &mux::runtime::validate_value<Xaml::Visibility>,
            [](mux::runtime::Object const& owner) { return bool(owner.try_as<IWindowChrome>()); }, nullptr
        };
    }

    Xaml::DependencyProperty WindowChrome::CaptionVisibilityProperty()
    {
        return mux::runtime::property(captionVisibility);
    }

    HRESULT __stdcall WindowChrome::get_CaptionVisibility(Xaml::Visibility* value) noexcept try
    {
        if (!value) return E_POINTER;
        *value = unbox_value<Xaml::Visibility>(GetValue(CaptionVisibilityProperty()));
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    void WindowChrome::initialize(UI::Windowing::AppWindow const& window, std::weak_ptr<mux::runtime::Host> host)
    {
        appWindow = window;
        IsTabStop(false);
        TabFocusNavigation(Xaml::Input::KeyboardNavigationMode::Cycle);
        HorizontalContentAlignment(Xaml::HorizontalAlignment::Stretch);
        VerticalContentAlignment(Xaml::VerticalAlignment::Stretch);
        if (!host.expired()) Loaded([host](Object const&, Xaml::RoutedEventArgs const&)
        {
            // Activation may precede the first layout of a templated child.
            auto surface = host.lock();
            if (surface && !surface->closing && !surface->focused.get() && surface->root &&
                UI::Input::InputFocusController::GetForIsland(surface->root.ContentIsland()).HasFocus())
                surface->navigate(false, true);
        });
        ApplyTemplate();
        refresh();
    }

    void WindowChrome::extend(bool value)
    {
        auto title = appWindow.TitleBar();
        title.ExtendsContentIntoTitleBar(value);
        if (value && appWindow && !styled)
        {
            // Apply the default once. Later toggles retain custom button colors.
            using Color = winrt::Windows::UI::Color;
            auto clear = box_value(Color{ 0, 255, 255, 255 }).as<winrt::Windows::Foundation::IReference<Color>>();
            title.ButtonBackgroundColor(clear);
            title.ButtonInactiveBackgroundColor(clear);
            styled = true;
        }
    }

    void WindowChrome::OnContentChanged(Object const&, Object const&)
    {
        if (auto root = XamlRoot())
            get_self<implementation::XamlRoot>(root)->changed(root, make<XamlRootChangedEventArgs>());
    }

    void WindowChrome::SetTitleBar(Xaml::UIElement const& value)
    {
        auto element = value ? value.as<Xaml::FrameworkElement>() : nullptr;
        if (auto previous = titleBar.get())
        {
            previous.LayoutUpdated(layout);
            previous.Loaded(loaded);
            previous.Unloaded(unloaded);
        }
        titleBar.set(element);
        if (element)
        {
            auto changed = [weak = make_weak(get_strong().as<Controls::ContentControl>())](auto const&, auto const&)
            {
                if (auto owner = weak.get())
                    static_cast<WindowChrome*>(get_self<Controls::implementation::ContentControl>(owner))->refresh();
            };
            layout = element.LayoutUpdated(changed);
            loaded = element.Loaded(changed);
            unloaded = element.Unloaded(changed);
        }
        refresh();
    }

    void WindowChrome::refresh()
    {
        if (!appWindow) return;
        auto pin = get_strong();
        auto presenter = appWindow.Presenter().try_as<UI::Windowing::OverlappedPresenter>();
        bool extended = presenter && presenter.HasTitleBar() && appWindow.TitleBar().ExtendsContentIntoTitleBar();
        update(captionVisibility, Source::Local, box_value(extended ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed));
        if (!appWindow) return;
        auto bar = titleBar.get();
        auto root = XamlRoot();
        auto surface = host();
        if (!extended || !bar || !root || bar.XamlRoot() != root || bar.Visibility() != Xaml::Visibility::Visible ||
            (surface && !mux::runtime::popups::allows_focus(*surface, bar)))
        {
            region(std::nullopt);
            return;
        }

        auto size = bar.RenderSize();
        auto bounds = bar.TransformToVisual(nullptr).TransformBounds({ 0, 0, size.Width, size.Height });
        auto pixel = [scale = root.RasterizationScale()](float value)
        {
            return int32_t(std::round(std::clamp(value * scale, double(INT_MIN), double(INT_MAX))));
        };
        region(Pixels{ pixel(bounds.X), pixel(bounds.Y), pixel(bounds.Width), pixel(bounds.Height) });
    }

    void WindowChrome::region(std::optional<Pixels> next)
    {
        if (next == caption || !appWindow) return;
        // Leave caption and passthrough regions installed by the app intact.
        auto source = UI::Input::InputNonClientPointerSource::GetForWindowId(appWindow.Id());
        auto kind = UI::Input::NonClientRegionKind::Caption;
        auto regions = source.GetRegionRects(kind);
        std::vector<Pixels> rects(regions.begin(), regions.end());
        if (caption)
            if (auto it = std::find(rects.begin(), rects.end(), *caption); it != rects.end()) rects.erase(it);
        if (next) rects.push_back(*next);
        if (rects.empty()) source.ClearRegionRects(kind);
        else source.SetRegionRects(kind, rects);
        caption = next;
    }

    void WindowChrome::disconnect()
    {
        SetTitleBar(nullptr);
        appWindow = nullptr;
        Content(nullptr);
    }
}

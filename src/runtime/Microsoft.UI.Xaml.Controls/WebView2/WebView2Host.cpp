// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/WebView2/WebView2.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/WebView2/WebView2Interop.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/CompositionTarget/CompositionTarget.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/ElementCompositionPreview/ElementCompositionPreview.mux.h"
#include <winrt/Windows.UI.ViewManagement.h>
#include <corewindow.h>
#include <dcomp.h>
#if __has_include(<CppWinrtContentExternalOutputLinkHelper.h>)
#include <CppWinrtContentExternalOutputLinkHelper.h>
#endif
#pragma comment(lib, "dcomp.lib")

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Preview = Hosting::implementation::ElementCompositionPreview;
        using Frames = Media::implementation::CompositionTarget;
        namespace settings = winrt::Windows::UI::ViewManagement;

        // Same system-compositor interface as InkCanvas. The public IXP
        // metadata does not expose the native DComp target.
        struct __declspec(uuid("033C5AC8-5D75-4B18-90AB-BE8EB8E1E633")) IExpCompositorInterop2 : ::IUnknown
        {
            virtual HRESULT STDMETHODCALLTYPE CreateDCompVisualUnderMUCVisual(
                ::IUnknown*, IDCompositionDesktopDevice*, IDCompositionTarget**) = 0;
        };
    }

    struct WebView2::Placement
    {
        weak_ref<Xaml::XamlRoot> root;
        UI::Composition::Visual visual{ nullptr };
        com_ptr<IDCompositionDesktopDevice> device;
        com_ptr<IDCompositionTarget> target;
#if __has_include(<CppWinrtContentExternalOutputLinkHelper.h>)
        ContentExternalLinkHelper::OutputLink output{ nullptr };
#endif
        HWND child{};
        settings::UISettings ui;
        settings::AccessibilitySettings accessibility;
        settings::UISettings::TextScaleFactorChanged_revoker scaleChanged;
        settings::AccessibilitySettings::HighContrastChanged_revoker contrastChanged;
        Xaml::XamlRoot::Changed_revoker rootChanged;
        event_token frame{};
        POINT origin{};
        Rect pixels{};
        std::optional<RECT> clip;
        double scale{};
        bool visible{};
        std::optional<std::chrono::steady_clock::time_point> hideAfter;

        ~Placement()
        {
            if (frame.value) Frames::Rendered(frame);
            target = nullptr;
            if (child && IsWindow(child)) DestroyWindow(child);
        }

        void create(UI::Composition::Compositor compositor, HWND window)
        {
#if __has_include(<CppWinrtContentExternalOutputLinkHelper.h>)
            output = ContentExternalLinkHelper::OutputLink::Create(compositor);
            target = output.DCompTarget();
            visual = output.PlacementVisual();
#else
            check_hresult(DCompositionCreateDevice3(nullptr, IID_PPV_ARGS(device.put())));
            // Provide the island with a hit-testable visual even when the
            // browser has to render through a separate desktop target.
            visual = compositor.CreateSpriteVisual();
            if (auto splice = compositor.try_as<IExpCompositorInterop2>())
            {
                if (SUCCEEDED(splice->CreateDCompVisualUnderMUCVisual(
                    reinterpret_cast<::IUnknown*>(winrt::get_abi(visual)), device.get(), target.put()))) return;
                target = nullptr;
            }

            // Lifted compositor without the native output-link helper. A
            // transparent, disabled child owns only the composition target.
            // Input and focus still flow through the island and XAML.
            child = check_pointer(CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TRANSPARENT | WS_EX_NOREDIRECTIONBITMAP,
                L"STATIC", nullptr, WS_CHILD | WS_DISABLED, 0, 0, 0, 0, window, nullptr, nullptr, nullptr));
            check_hresult(device->CreateTargetForHwnd(child, TRUE, target.put()));
#endif
        }
    };

    HWND WebView2::parent_window()
    {
        if (auto owner = host(); owner && owner->window) return owner->window;
        if (auto core = winrt::Windows::UI::Core::CoreWindow::GetForCurrentThread())
        {
            HWND window{};
            check_hresult(core.as<::ICoreWindowInterop>()->get_WindowHandle(&window));
            if (window) return window;
        }
        // EnsureCoreWebView2Async is legal before attachment to a XamlRoot.
        if (!temporary)
            temporary = check_pointer(CreateWindowExW(0, L"STATIC", L"WebView2 Temporary Parent",
                WS_OVERLAPPED, 0, 0, 0, 0, nullptr, nullptr, nullptr, nullptr));
        return temporary;
    }

    void WebView2::attach()
    {
        if (!controller || !IsLoaded() || closed) return;
        auto current = XamlRoot();
        auto window = parent_window();
        if (placement && placement->root.get() == current && window == parentWindow)
        {
            synchronize();
            return;
        }
        detach(false);
        if (window != parentWindow)
        {
            controller.ParentWindow(web::CoreWebView2ControllerWindowReference::CreateFromWindowHandle(
                reinterpret_cast<uint64_t>(window)));
            parentWindow = window;
            if (temporary && temporary != window) DestroyWindow(std::exchange(temporary, nullptr));
        }

        auto state = std::make_shared<Placement>();
        state->root = current;
        state->create(Preview::GetElementVisual(self()).Compositor(), window);
        auto interop = m_coreWebViewCompositionController.as<ICoreWebView2CompositionControllerInterop>();
        check_hresult(interop->put_RootVisualTarget(state->target.get()));
        placement = state;
        try
        {
            if (state->device) check_hresult(state->device->Commit());
            if (state->visual) Preview::SetElementChildVisual(self(), state->visual);
            auto weak = get_weak();
            state->rootChanged = current.Changed(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto view = weak.get()) view->synchronize();
            });
            auto refresh = [weak, queue = DispatcherQueue()](auto const&, auto const&)
            {
                if (queue) queue.TryEnqueue([weak]
                {
                    if (auto view = weak.get())
                    {
                        view->update_background();
                        view->synchronize();
                    }
                });
            };
            state->scaleChanged = state->ui.TextScaleFactorChanged(auto_revoke, refresh);
            state->contrastChanged = state->accessibility.HighContrastChanged(auto_revoke, refresh);
            state->frame = Frames::Rendered([weak](auto const&, auto const&)
            {
                if (auto view = weak.get()) view->synchronize();
            });
            update_background();
            synchronize();
        }
        catch (...)
        {
            detach(false);
            throw;
        }
    }

    void WebView2::detach(bool final)
    {
        auto state = std::exchange(placement, {});
        if (!state) return;
        if (controller) while_open([&] { controller.IsVisible(false); });
        if (auto interop = m_coreWebViewCompositionController.try_as<ICoreWebView2CompositionControllerInterop>())
            interop->put_RootVisualTarget(nullptr);
        if (!final && state->visual && Preview::GetElementChildVisual(self()) == state->visual)
            Preview::SetElementChildVisual(self(), nullptr);
    }

    void WebView2::update_background()
    {
        if (!placement) return;
        auto highContrast = placement->accessibility.HighContrast();
        Color color = ActualTheme() == Xaml::ElementTheme::Dark ? Color{ 255, 32, 32, 32 } : Color{ 255, 243, 243, 243 };
        if (highContrast)
        {
            auto system = GetSysColor(COLOR_WINDOW);
            color = { 255, GetRValue(system), GetGValue(system), GetBValue(system) };
        }
        if (auto value = resource(highContrast ? L"SystemColorWindowColor" : L"SolidBackgroundFillColorBase"))
            color = unbox_value_or<Color>(*value, color);
#if __has_include(<CppWinrtContentExternalOutputLinkHelper.h>)
        placement->output.BackgroundColor(color);
#else
        auto sprite = placement->visual.as<UI::Composition::SpriteVisual>();
        if (DefaultBackgroundColor().A == 0) color = {};
        sprite.Brush(sprite.Compositor().CreateColorBrush(color));
#endif
    }

    void WebView2::synchronize()
    {
        auto state = placement;
        auto current = XamlRoot();
        if (!state || !controller || !current || !IsLoaded()) return;
        while_open([&]
        {
            m_rasterizationScale = static_cast<float>(current.RasterizationScale());
            const auto scale = m_rasterizationScale * state->ui.TextScaleFactor();
            if (state->scale != scale)
            {
                controller.RasterizationScale(scale);
                state->scale = scale;
            }

            auto position = world_transform().TransformPoint({ 0, 0 });
            auto size = RenderSize();
            auto px = [this](float value) { return std::ceil(value * m_rasterizationScale); };
            Rect area{ px(position.x), px(position.y), px(size.Width), px(size.Height) };
            if (area != state->pixels)
            {
                controller.Bounds(area);
                if (state->child)
                    SetWindowPos(state->child, nullptr, int(area.X), int(area.Y), int(area.Width), int(area.Height),
                        SWP_NOZORDER | SWP_NOACTIVATE);
                state->pixels = area;
            }
            if (state->visual)
            {
                const auto inverse = 1.f / m_rasterizationScale;
                state->visual.Size({ size.Width * m_rasterizationScale, size.Height * m_rasterizationScale });
                state->visual.Scale({ inverse, inverse, 1.f });
            }

            POINT origin{};
            if (ClientToScreen(parentWindow, &origin) && (state->origin.x != origin.x || state->origin.y != origin.y))
            {
                state->origin = origin;
                controller.NotifyParentWindowPositionChanged();
            }

            bool visible = current.IsHostVisible();
            RECT viewport{ LONG(area.X), LONG(area.Y), LONG(area.X + area.Width), LONG(area.Y + area.Height) };
            for (auto item = self(); visible && item; item = node(item).visual_parent())
            {
                visible = item.Visibility() == Xaml::Visibility::Visible;
                if (!state->child) continue;
                // A native target does not inherit the visual tree's clips.
                // Constrain it to the same viewport when scrolling.
                if (item.Opacity() <= 0) visible = false;
                auto& entry = node(item);
                if (auto clip = entry.local_clip())
                {
                    auto transform = entry.world_transform();
                    auto left = clip->X, right = left + clip->Width;
                    auto top = clip->Y, bottom = top + clip->Height;
                    auto a = transform.TransformPoint({ left, top });
                    auto b = transform.TransformPoint({ left, bottom });
                    auto c = transform.TransformPoint({ right, top });
                    auto d = transform.TransformPoint({ right, bottom });
                    RECT limit{ LONG(px(std::min({ a.x, b.x, c.x, d.x }))), LONG(px(std::min({ a.y, b.y, c.y, d.y }))),
                        LONG(px(std::max({ a.x, b.x, c.x, d.x }))), LONG(px(std::max({ a.y, b.y, c.y, d.y }))) };
                    if (!IntersectRect(&viewport, &viewport, &limit)) visible = false;
                }
            }
            if (visible && state->child)
            {
                OffsetRect(&viewport, -int(area.X), -int(area.Y));
                if (!state->clip || !EqualRect(&viewport, &*state->clip))
                {
                    auto region = CreateRectRgnIndirect(&viewport);
                    if (region && SetWindowRgn(state->child, region, TRUE)) state->clip = viewport;
                    else if (region) DeleteObject(region);
                }
            }
            // Keep the browser running briefly during a XAML hide transition.
            if (visible || !current.IsHostVisible()) state->hideAfter.reset();
            else if (state->visible)
            {
                auto now = std::chrono::steady_clock::now();
                if (!state->hideAfter) state->hideAfter = now + std::chrono::milliseconds(200);
                if (now < *state->hideAfter && !state->child) return;
            }
            if (state->visible != visible)
            {
                state->visible = visible;
                controller.IsVisible(visible);
                if (state->child) ShowWindow(state->child, visible ? SW_SHOWNOACTIVATE : SW_HIDE);
            }
            if (visible) move_focus();
        });
    }
}

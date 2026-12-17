// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/WebView2/WebView2.h"
#include "xaml/Microsoft.UI.Xaml.Controls/WebView2/WebView2Interop.h"
#include "xaml/Microsoft.UI.Xaml.Media/CompositionTarget/CompositionTarget.h"
#include "xaml/Microsoft.UI.Xaml.Hosting/ElementCompositionPreview/ElementCompositionPreview.h"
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

#define WINUI_XAML_FROM_WEBVIEW2HOST
#include "xaml/Microsoft.UI.Xaml.Controls/WebView2/WebView2.cpp"
#undef WINUI_XAML_FROM_WEBVIEW2HOST
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/Application/Application.h"
#include "xaml/Microsoft.UI.Xaml.Media.Animation/ConnectedAnimationService/ConnectedAnimationService.h"
#include "xaml/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSource/DesktopWindowXamlSource.h"
#include "xaml/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSourceGotFocusEventArgs/DesktopWindowXamlSourceGotFocusEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSourceTakeFocusRequestedEventArgs/DesktopWindowXamlSourceTakeFocusRequestedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.h"
#include "xaml/hosting/Host.h"
#include "xaml/Microsoft.UI.Xaml/XamlIsland/BackdropTarget.h"
#include "xaml/Microsoft.UI.Xaml.Hosting/XamlIslandRoot/XamlIslandRoot.h"
#include "xaml/Microsoft.UI.Xaml.Settings/XamlOptionalChanges/XamlOptionalChanges.h"
#include "xaml/Microsoft.UI.Xaml/XamlRoot/XamlRoot.h"
#include "xaml/Microsoft.UI.Xaml/XamlRootChangedEventArgs/XamlRootChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Hosting/XamlShutdownCompletedOnThreadEventArgs/XamlShutdownCompletedOnThreadEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Hosting/XamlSourceFocusNavigationRequest/XamlSourceFocusNavigationRequest.h"
#include "xaml/Microsoft.UI.Xaml.Hosting/XamlSourceFocusNavigationResult/XamlSourceFocusNavigationResult.h"

#include <winrt/Microsoft.UI.Interop.h>
#include <commctrl.h>

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    namespace
    {
        // The shutdown handler holds the strong reference until this queue is drained.
        thread_local weak_ref<Hosting::WindowsXamlManager> manager;
        std::mutex managerMutex;
        size_t activeManagers{};
        void release_manager()
        {
            std::scoped_lock lock(managerMutex);
            if (--activeManagers == 0) mux::runtime::release_identifiers();
        }

        using Node = Xaml::implementation::UIElement;
        using Direction = Hosting::XamlSourceFocusNavigationReason;

        // DesktopWindowXamlSource may receive a backdrop before the bridge
        // exists. Its ContentIsland is the composition target for that source.
        void source_backdrop(Xaml::XamlRoot root, Xaml::Media::SystemBackdrop next)
        {
            auto state = get_self<Xaml::implementation::XamlRoot>(root);
            if ((next && state->sourceBackdrop == next) || !state->island) return;
            Xaml::implementation::replace_backdrop(state->sourceBackdrop, next,
                state->island.as<Xaml::implementation::BackdropTarget>(), root, state->backdropGeneration,
                [state](Xaml::Media::SystemBackdrop const& update) { state->sourceBackdrop = update; });
        }

        LRESULT CALLBACK input(HWND window, UINT message, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data)
        {
            if (message == WM_NCDESTROY) RemoveWindowSubclass(window, input, id);
            auto source = reinterpret_cast<DesktopWindowXamlSource*>(data)->get_strong();
            if (!source->closed && source->host && source->host->window == window)
            {
                try
                {
                    if (message == WM_NCDESTROY) source->host->window = nullptr;
                    else if (message == WM_SIZE) source->synchronize();
                }
                catch (...) { return DefSubclassProc(window, message, w, l); }
            }
            return DefSubclassProc(window, message, w, l);
        }
    }

#define WINUI_XAML_ISLAND
#include "xaml/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.cpp"
#undef WINUI_XAML_ISLAND

#define WINUI_XAML_ISLAND
#include "xaml/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSource/DesktopWindowXamlSource.cpp"
#undef WINUI_XAML_ISLAND
}

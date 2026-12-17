// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTip.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTipClosedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTipClosingEventArgs.h"
#include <winrt/Windows.ApplicationModel.h>
#include "Controls.TeachingTipOpenedEventArgs.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        template<typename Args>
        using TipHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::TeachingTip, Args>;

        hstring notification(hstring const& title)
        {
            hstring appName;
            try { appName = winrt::Windows::ApplicationModel::Package::Current().DisplayName(); }
            catch (hresult_error const&) {} // Unpackaged process.
            auto format = appName.empty() ?
                bar_resource(L"TeachingTipNotificationWithoutAppName", L"Press F6 to go to new notification, %1!s!.") :
                bar_resource(L"TeachingTipNotification", L"Press F6 to go to new notification from %1!s!, %2!s!.");
            DWORD_PTR values[]{ reinterpret_cast<DWORD_PTR>(appName.empty() ? title.c_str() : appName.c_str()),
                reinterpret_cast<DWORD_PTR>(title.c_str()) };
            wchar_t* buffer{};
            auto length = FormatMessageW(FORMAT_MESSAGE_FROM_STRING | FORMAT_MESSAGE_ARGUMENT_ARRAY |
                FORMAT_MESSAGE_ALLOCATE_BUFFER, format.c_str(), 0, 0, reinterpret_cast<wchar_t*>(&buffer), 0,
                reinterpret_cast<va_list*>(values));
            std::unique_ptr<wchar_t, decltype(&LocalFree)> storage(buffer, LocalFree);
            return length ? hstring(buffer, length) : title;
        }
    }

#define WINUI_XAML_FROM_TEACHINGTIPPOPUP
#include "xaml/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTip.cpp"
#undef WINUI_XAML_FROM_TEACHINGTIPPOPUP
}

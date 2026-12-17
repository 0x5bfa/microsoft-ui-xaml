// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/Window/Window.h"

#include <appmodel.h>
#include <dwmapi.h>
#include <shellscalingapi.h>
#include <strsafe.h>
#include <winrt/Microsoft.Windows.Storage.h>
#pragma comment(lib, "dwmapi.lib")

// Use the same monitor fitting and ApplyWindowAction light-up as the desktop
// implementation. Only the unused string/registry helpers require WIL.
#define WINUI_PLACEMENTEX
#define WINUI_PLACEMENTEX_LIGHTUP
#if __has_include(<wil/stl.h>)
#include <wil/stl.h>
#else
#define WI_IsFlagSet(value, flag) (((value) & (flag)) == (flag))
#define WI_AreAllFlagsClear(value, mask) (((value) & (mask)) == 0)
#define WI_SetFlag(value, flag) ((value) |= (flag))
#define WI_SetAllFlags(value, mask) ((value) |= (mask))
#define WI_ClearFlag(value, flag) ((value) &= ~(flag))
#endif
#include "thirdparty/PlacementEx/MonitorData.h"
#include "thirdparty/PlacementEx/MiscUser32.h"
#include "thirdparty/PlacementEx/WindowActions.h"
#include "thirdparty/PlacementEx/PlacementEx.h"
#if !__has_include(<wil/stl.h>)
#undef WI_IsFlagSet
#undef WI_AreAllFlagsClear
#undef WI_SetFlag
#undef WI_SetAllFlags
#undef WI_ClearFlag
#endif

namespace winrt::Microsoft::UI::Xaml::implementation
{
    namespace
    {
        namespace storage = winrt::Microsoft::Windows::Storage;
        using Settings = winrt::Windows::Foundation::Collections::IPropertySet;

        // Version 1 is a fixed header followed by the exact UTF-16 placement
        // id, without a terminator. See docs/design-notes/window-placement.md.
        enum class State : uint32_t
        {
            Normal, Maximized, MinimizedFromNormal, Snapped, MinimizedFromMaximized, MinimizedFromSnapped
        };

        struct PlacementRecord
        {
            uint32_t version;
            FILETIME savedAt;
            GUID virtualDesktopId;
            RECT normalRect, workArea, snapRect;
            uint32_t dpi;
            State state;
            wchar_t deviceName[32];
            uint32_t idLength;
        };

        static_assert(sizeof(PlacementRecord) == 152 && offsetof(PlacementRecord, idLength) == 148);

        Settings settings()
        {
            UINT32 length{};
            if (GetCurrentPackageFullName(&length, nullptr) != ERROR_INSUFFICIENT_BUFFER) return nullptr;
            return storage::ApplicationData::GetDefault().LocalSettings().CreateContainer(
                L"Microsoft.UI.Xaml.WindowPlacement", storage::ApplicationDataCreateDisposition::Always).Values();
        }

        hstring placement_key(hstring const& id)
        {
            uint64_t hash = 14695981039346656037ULL;
            for (auto c : id)
            {
                hash = (hash ^ (c & 0xff)) * 1099511628211ULL;
                hash = (hash ^ (c >> 8)) * 1099511628211ULL;
            }
            wchar_t key[19]{};
            check_hresult(StringCchPrintfW(key, ARRAYSIZE(key), L"P_%016llx", hash));
            return key;
        }

        bool valid(RECT const& r)
        {
            auto width = int64_t(r.right) - r.left;
            auto height = int64_t(r.bottom) - r.top;
            return width > 0 && width <= 65535 && height > 0 && height <= 65535;
        }
    }

#define WINUI_XAML_FROM_WINDOWPLACEMENT_1
#include "xaml/Microsoft.UI.Xaml/Window/Window.cpp"
#undef WINUI_XAML_FROM_WINDOWPLACEMENT_1
 // Settings are optional, including on unpackaged hosts.

#define WINUI_XAML_FROM_WINDOWPLACEMENT_2
#include "xaml/Microsoft.UI.Xaml/Window/Window.cpp"
#undef WINUI_XAML_FROM_WINDOWPLACEMENT_2
}

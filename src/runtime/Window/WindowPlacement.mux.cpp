// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Window/Window.mux.h"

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
#include "../../../external/inc/PlacementEx/User32Utils.h"
#else
#define WI_IsFlagSet(value, flag) (((value) & (flag)) == (flag))
#define WI_AreAllFlagsClear(value, mask) (((value) & (mask)) == 0)
#define WI_SetFlag(value, flag) ((value) |= (flag))
#define WI_SetAllFlags(value, mask) ((value) |= (mask))
#define WI_ClearFlag(value, flag) ((value) &= ~(flag))
#include "../../../external/inc/PlacementEx/MonitorData.h"
#include "../../../external/inc/PlacementEx/MiscUser32.h"
#include "../../../external/inc/PlacementEx/WindowActions.h"
#include "../../../external/inc/PlacementEx/PlacementEx.h"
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

    void Window::PlacementId(hstring const& value)
    {
        tracking.check_thread();
        if (value.size() > MAX_PATH) throw hresult_invalid_argument();
        placement = value;
    }

    bool Window::restore_placement() noexcept try
    {
        if (placement.empty()) return false;
        auto values = settings();
        auto key = placement_key(placement);
        if (!values || !values.HasKey(key)) return false;
        auto value = values.Lookup(key).as<winrt::Windows::Foundation::IPropertyValue>();
        if (value.Type() != winrt::Windows::Foundation::PropertyType::UInt8Array) return false;
        com_array<uint8_t> bytes;
        value.GetUInt8Array(bytes);
        PlacementRecord record{};
        auto idBytes = placement.size() * sizeof(wchar_t);
        if (bytes.size() != sizeof(record) + idBytes) return false;
        memcpy(&record, bytes.data(), sizeof(record));
        if (record.version != 1 || record.idLength != placement.size() ||
            memcmp(bytes.data() + sizeof(record), placement.c_str(), idBytes) ||
            !valid(record.normalRect) || !valid(record.workArea) || record.dpi < 96 || record.dpi > 9600 ||
            record.state > State::MinimizedFromSnapped) return false;
        auto end = std::end(record.deviceName);
        auto zero = std::find(std::begin(record.deviceName), end, L'\0');
        if (zero == end || std::any_of(zero, end, [](wchar_t c) { return c != 0; })) return false;

        PlacementEx saved{};
        saved.normalRect = record.normalRect;
        saved.workArea = record.workArea;
        saved.dpi = record.dpi;
        memcpy(saved.deviceName, record.deviceName, sizeof(saved.deviceName));
        if (!saved.IsValid()) return false;
        // Reopen a minimized window at its restore target, including the snap slot.
        saved.showCmd = record.state == State::Maximized || record.state == State::MinimizedFromMaximized ?
            SW_MAXIMIZE : SW_NORMAL;
        bool snapped = record.state == State::Snapped || record.state == State::MinimizedFromSnapped;
        RECT empty{}, intersection{};
        if (snapped || !EqualRect(&record.snapRect, &empty))
        {
            if (!valid(record.snapRect) || !IntersectRect(&intersection, &record.snapRect, &record.workArea)) return false;
            saved.arrangeRect = record.snapRect;
        }
        saved.flags = PlacementFlags::KeepHidden | PlacementFlags::NoActivate;
        if (snapped) saved.flags |= PlacementFlags::Arranged;
        if (GetWindowLongPtrW(handle, GWL_STYLE) & WS_THICKFRAME) saved.flags |= PlacementFlags::AllowSizing;
        return PlacementEx::SetPlacement(handle, &saved);
    }
    catch (...) { return false; } // Settings are optional, including on unpackaged hosts.

    void Window::save_placement() noexcept try
    {
        if (placement.empty()) return;
        auto values = settings();
        if (!values) return;
        PlacementEx saved{};
        if (!PlacementEx::GetPlacement(handle, &saved) || saved.HasFlag(PlacementFlags::FullScreen) ||
            !saved.IsValid() || !valid(saved.normalRect) || !valid(saved.workArea) || saved.dpi > 9600) return;
        bool snapped = saved.HasFlag(PlacementFlags::Arranged) || saved.HasFlag(PlacementFlags::RestoreToArranged);
        RECT intersection{};
        if (snapped && (!valid(saved.arrangeRect) || !IntersectRect(&intersection, &saved.arrangeRect, &saved.workArea))) return;

        PlacementRecord record{};
        record.version = 1;
        GetSystemTimeAsFileTime(&record.savedAt);
        record.normalRect = saved.normalRect;
        record.workArea = saved.workArea;
        if (snapped) record.snapRect = saved.arrangeRect;
        record.dpi = saved.dpi;
        if (PlacementEx::IsMinimizeShowCmd(saved.showCmd))
            record.state = saved.HasFlag(PlacementFlags::RestoreToMaximized) ? State::MinimizedFromMaximized :
                snapped ? State::MinimizedFromSnapped : State::MinimizedFromNormal;
        else record.state = saved.showCmd == SW_MAXIMIZE ? State::Maximized : snapped ? State::Snapped : State::Normal;
        check_hresult(StringCchCopyW(record.deviceName, ARRAYSIZE(record.deviceName), saved.deviceName));
        record.idLength = placement.size();
        auto idBytes = record.idLength * sizeof(wchar_t);
        std::vector<uint8_t> bytes(sizeof(record) + idBytes);
        memcpy(bytes.data(), &record, sizeof(record));
        memcpy(bytes.data() + sizeof(record), placement.c_str(), idBytes);
        values.Insert(placement_key(placement), winrt::Windows::Foundation::PropertyValue::CreateUInt8Array(bytes));
    }
    catch (...) { /* A failed settings write must never prevent shutdown. */ }
}

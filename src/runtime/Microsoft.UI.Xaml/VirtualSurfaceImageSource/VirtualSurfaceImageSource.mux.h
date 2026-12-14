// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Imaging.VirtualSurfaceImageSource.g.h"
#include "runtime/Microsoft.UI.Xaml.Media.Imaging/SurfaceImageSource/SurfaceImageSource.mux.h"
#include <map>

namespace winrt::Microsoft::UI::Xaml::implementation { struct UIElement; }

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    struct VirtualSurfaceImageSource : VirtualSurfaceImageSourceT<VirtualSurfaceImageSource, SurfaceImageSource>
    {
        template<class Base> using Factory = Base;
        VirtualSurfaceImageSource(int32_t width, int32_t height, bool opaque = false);
        int32_t query_interface_tearoff(guid const&, void**) const noexcept override;
        void visible_region(winrt::Windows::Foundation::Rect const&) override;
        void contents_lost() override;
        struct Tile
        {
            LONG x, y;
            Frame frame;
        };
        static winrt::Windows::Foundation::Rect viewport(Xaml::implementation::UIElement*, winrt::Windows::Foundation::Rect const&);
        std::vector<Tile> snapshot(winrt::Windows::Foundation::Rect const&) const;
        bool ready() const { return !tiles.empty(); }

    private:
        struct Interop final : Legacy<surfaces::Virtual>
        {
            explicit Interop(VirtualSurfaceImageSource& source) : Legacy<surfaces::Virtual>(source), image(source) {}
            VirtualSurfaceImageSource& image;
            HRESULT __stdcall Invalidate(RECT) noexcept override;
            HRESULT __stdcall GetUpdateRectCount(DWORD*) noexcept override;
            HRESULT __stdcall GetUpdateRects(RECT*, DWORD) noexcept override;
            HRESULT __stdcall GetVisibleBounds(RECT*) noexcept override;
            HRESULT __stdcall RegisterForUpdatesNeeded(surfaces::Updates*) noexcept override;
            HRESULT __stdcall Resize(INT, INT) noexcept override;
        };
        mutable Interop interop{ *this };

        struct Slot
        {
            Frame frame;
            ULONGLONG used{};
        };
        using Tiles = std::map<std::pair<LONG, LONG>, Slot>;
        Tiles tiles;
        void store(RECT const&, Frame const&) override;
        void trim(RECT const&);
        void release_standby(RECT const&);
        UI::Dispatching::DispatcherQueueTimer expiry{ nullptr };
        RECT bounds() const;
        void dirty(RECT const&);
        void schedule();
        void dispatch();
        bool queued{};
        RECT visible{}, pendingVisible{}, priority{};
        bool collected{};
        std::vector<RECT> invalid, needed;
        com_ptr<surfaces::Updates> callback;
    };
}

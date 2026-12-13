// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Imaging.VirtualSurfaceImageSource.g.h"
#include "runtime/SurfaceImageSource/SurfaceImageSource.mux.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    struct VirtualSurfaceImageSource : VirtualSurfaceImageSourceT<VirtualSurfaceImageSource, SurfaceImageSource>
    {
        template<class Base> using Factory = Base;
        VirtualSurfaceImageSource(int32_t width, int32_t height, bool opaque = false);
        int32_t query_interface_tearoff(guid const&, void**) const noexcept override;
        void visible_region(winrt::Windows::Foundation::Rect const&) override;
        void contents_lost() override;
        void updated(RECT const&) override;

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

        RECT bounds() const;
        void dirty(RECT const&);
        void schedule();
        void dispatch();
        bool queued{};
        RECT visible{}, pendingVisible{};
        bool collected{};
        std::vector<RECT> invalid, needed;
        com_ptr<surfaces::Updates> callback;
    };
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Imaging.SurfaceImageSource.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/ImageSource/ImageSource.mux.h"
#include "SurfaceInterop.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    struct SurfaceImageSource : SurfaceImageSourceT<SurfaceImageSource, Media::implementation::ImageSource>
    {
        SurfaceImageSource(int32_t width, int32_t height, bool opaque = false);
        ~SurfaceImageSource();
        int32_t query_interface_tearoff(guid const&, void**) const noexcept override;

        template<class Base> struct Factory : Base
        {
            struct Manager final : surfaces::Adapter<Factory, surfaces::Manager>
            {
                explicit Manager(Factory& factory) : surfaces::Adapter<Factory, surfaces::Manager>(factory) {}
                HRESULT __stdcall FlushAllSurfacesWithDevice(::IUnknown* device) noexcept override
                {
                    return surfaces::flush(device);
                }
            };
            mutable Manager manager{ *this };
            int32_t query_interface_tearoff(guid const& id, void** result) const noexcept override
            {
                if (id != guid{ __uuidof(surfaces::Manager) }) return E_NOINTERFACE;
                *result = static_cast<surfaces::Manager*>(&manager);
                manager.AddRef();
                return S_OK;
            }
        };

    protected:
        SurfaceImageSource();
        void initialize(int32_t width, int32_t height, bool opaque);
        bool drawing();
        LONG max_texture_size();
        void resize(int32_t width, int32_t height);
        // Drawing yields a snapshot of just the submitted rectangle. Virtual
        // sources distribute it over tiles, ordinary sources keep one frame.
        static Frame compose(RECT const& area, Frame const& previous, RECT const& update, Frame const& pixels);
        virtual void store(RECT const&, Frame const&);
        virtual void contents_lost();
        HRESULT set_device(::IUnknown*, bool d2d) noexcept;
        HRESULT begin(RECT const&, REFIID, void**, POINT*, bool d2d) noexcept;
        HRESULT end(bool d2d) noexcept;
        HRESULT suspend(bool pause) noexcept;
        bool on_ui_thread() const { return thread == GetCurrentThreadId(); }

        template<class Interface> struct Legacy : surfaces::Adapter<SurfaceImageSource, Interface>
        {
            explicit Legacy(SurfaceImageSource& owner) : surfaces::Adapter<SurfaceImageSource, Interface>(owner) {}
            HRESULT __stdcall SetDevice(IDXGIDevice* device) noexcept override { return this->owner.set_device(device, false); }
            HRESULT __stdcall BeginDraw(RECT rect, IDXGISurface** value, POINT* offset) noexcept override
            {
                return this->owner.begin(rect, __uuidof(IDXGISurface), reinterpret_cast<void**>(value), offset, false);
            }
            HRESULT __stdcall EndDraw() noexcept override { return this->owner.end(false); }
        };

    private:
        struct Direct final : surfaces::Adapter<SurfaceImageSource, surfaces::Direct2D>
        {
            explicit Direct(SurfaceImageSource& value) : surfaces::Adapter<SurfaceImageSource, surfaces::Direct2D>(value) {}
            HRESULT __stdcall SetDevice(::IUnknown* device) noexcept override { return owner.set_device(device, true); }
            HRESULT __stdcall BeginDraw(RECT const& rect, REFIID iid, void** value, POINT* offset) noexcept override
            {
                return owner.begin(rect, iid, value, offset, true);
            }
            HRESULT __stdcall EndDraw() noexcept override { return owner.end(true); }
            HRESULT __stdcall SuspendDraw() noexcept override { return owner.suspend(true); }
            HRESULT __stdcall ResumeDraw() noexcept override { return owner.suspend(false); }
        };
        mutable Legacy<surfaces::Native> native{ *this };
        mutable Direct direct{ *this };
        DWORD thread{ GetCurrentThreadId() };
        event_token lost{};
        struct Drawing;
        std::unique_ptr<Drawing> state;
    };
}

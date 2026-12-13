// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <dxgi.h>

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation::surfaces
{
    // Native ABI from microsoft.ui.xaml.media.dxinterop.idl. Objects that
    // expose these tear-offs delegate identity and lifetime to the WinRT owner.
    struct __declspec(uuid("e4cecd6c-f14b-4f46-83c3-8bbda27c6504")) Native : ::IUnknown
    {
        virtual HRESULT __stdcall SetDevice(IDXGIDevice*) = 0;
        virtual HRESULT __stdcall BeginDraw(RECT, IDXGISurface**, POINT*) = 0;
        virtual HRESULT __stdcall EndDraw() = 0;
    };

    struct __declspec(uuid("e8e84ac7-b7b8-40f4-b033-f877a756c52b")) Updates : ::IUnknown
    {
        virtual HRESULT __stdcall UpdatesNeeded() = 0;
    };

    struct __declspec(uuid("9e43c18e-7816-474c-840f-5c9c8b0e2207")) Virtual : Native
    {
        virtual HRESULT __stdcall Invalidate(RECT) = 0;
        virtual HRESULT __stdcall GetUpdateRectCount(DWORD*) = 0;
        virtual HRESULT __stdcall GetUpdateRects(RECT*, DWORD) = 0;
        virtual HRESULT __stdcall GetVisibleBounds(RECT*) = 0;
        virtual HRESULT __stdcall RegisterForUpdatesNeeded(Updates*) = 0;
        virtual HRESULT __stdcall Resize(INT, INT) = 0;
    };

    struct __declspec(uuid("cb833102-d5d1-448b-a31a-52a9509f24e6")) Direct2D : ::IUnknown
    {
        virtual HRESULT __stdcall SetDevice(::IUnknown*) = 0;
        virtual HRESULT __stdcall BeginDraw(RECT const&, REFIID, void**, POINT*) = 0;
        virtual HRESULT __stdcall EndDraw() = 0;
        virtual HRESULT __stdcall SuspendDraw() = 0;
        virtual HRESULT __stdcall ResumeDraw() = 0;
    };

    struct __declspec(uuid("81521d7e-ff74-4a6b-8289-44bfd11cf0cc")) Manager : ::IUnknown
    {
        virtual HRESULT __stdcall FlushAllSurfacesWithDevice(::IUnknown*) = 0;
    };

    template<class T, class Interface>
    struct Adapter : Interface
    {
        explicit Adapter(T& object) : owner(object) {}
        T& owner;
        HRESULT __stdcall QueryInterface(REFIID id, void** result) noexcept final { return owner.QueryInterface(id, result); }
        ULONG __stdcall AddRef() noexcept final { return owner.AddRef(); }
        ULONG __stdcall Release() noexcept final { return owner.Release(); }
    };

    HRESULT flush(::IUnknown*) noexcept;
}

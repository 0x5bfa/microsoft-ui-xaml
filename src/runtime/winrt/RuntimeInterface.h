// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <inspectable.h>
#include "ComBase.h"

// Include before generated projections. Win32 and LayoutStorage macros
// would otherwise rewrite projected methods and property names.
#undef DesiredSize
#undef RenderSize
#undef VisualOffset
#undef GetCurrentTime
#undef WINRT_LEAN_AND_MEAN
// The OSS WinUIDetails library uses /await. This code consumes projected
// names and GUIDs only. No coroutine handles cross the library boundary.
#pragma push_macro("_ALLOW_COROUTINE_ABI_MISMATCH")
#define _ALLOW_COROUTINE_ABI_MISMATCH
#include <winrt/base.h>
#pragma pop_macro("_ALLOW_COROUTINE_ABI_MISMATCH")

namespace DirectUI
{
    // C++/WinRT 2.x operator== uses memcmp, which is not constexpr.
    template<typename Projected, typename Abi>
    constexpr bool MatchesRuntimeInterface()
    {
        constexpr auto projected = winrt::guid_of<Projected>();
        constexpr auto abi = __uuidof(Abi);
        for (unsigned i = 0; i < 8; ++i)
        {
            if (projected.Data4[i] != abi.Data4[i]) return false;
        }
        return projected.Data1 == abi.Data1 && projected.Data2 == abi.Data2 && projected.Data3 == abi.Data3;
    }

    // The generated interface methods use the lifetime and identity of their owning runtime object.
    template <typename Derived, typename Interface, typename Owner>
    class RuntimeInterface : public winrt::impl::producer<Derived, Interface>
    {
    public:
        using InterfaceType = Interface;

        explicit RuntimeInterface(Owner& owner) noexcept : m_owner(owner) {}

        int32_t __stdcall QueryInterface(winrt::guid const& iid, void** value) noexcept
        {
            return inspectable().QueryInterface(iid, value);
        }

        uint32_t __stdcall AddRef() noexcept
        {
            return inspectable().AddRef();
        }

        uint32_t __stdcall Release() noexcept
        {
            return inspectable().Release();
        }

        int32_t __stdcall GetIids(ULONG* count, IID** iids) noexcept
        {
            return inspectable().GetIids(count, iids);
        }

        int32_t abi_GetRuntimeClassName(void** name) noexcept
        {
            return inspectable().GetRuntimeClassName(reinterpret_cast<HSTRING*>(name));
        }

        int32_t abi_GetTrustLevel(winrt::Windows::Foundation::TrustLevel* level) noexcept
        {
            return inspectable().GetTrustLevel(reinterpret_cast<TrustLevel*>(level));
        }

    protected:
        Owner& m_owner;

    private:
        IInspectable& inspectable() noexcept { return static_cast<ctl::ComBase&>(m_owner); }
    };
}

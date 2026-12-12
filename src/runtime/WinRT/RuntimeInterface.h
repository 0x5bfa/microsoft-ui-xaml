// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <inspectable.h>
#include <winrt/base.h>

namespace DirectUI
{
    // The generated interface methods use the lifetime and identity of their owning runtime object.
    template <typename Derived, typename Interface, typename Owner>
    class RuntimeInterface : public winrt::impl::producer<Derived, Interface>
    {
    public:
        using InterfaceType = Interface;

        explicit RuntimeInterface(Owner& owner) noexcept : m_owner(owner) {}

        int32_t __stdcall QueryInterface(winrt::guid const& iid, void** value) noexcept override
        {
            return m_owner.QueryInterface(iid, value);
        }

        uint32_t __stdcall AddRef() noexcept override
        {
            return m_owner.AddRef();
        }

        uint32_t __stdcall Release() noexcept override
        {
            return m_owner.Release();
        }

        int32_t __stdcall GetIids(uint32_t* count, winrt::guid** iids) noexcept override
        {
            return m_owner.GetIids(reinterpret_cast<ULONG*>(count), reinterpret_cast<IID**>(iids));
        }

        int32_t abi_GetRuntimeClassName(void** name) noexcept
        {
            return m_owner.GetRuntimeClassName(reinterpret_cast<HSTRING*>(name));
        }

        int32_t abi_GetTrustLevel(winrt::Windows::Foundation::TrustLevel* level) noexcept
        {
            return m_owner.GetTrustLevel(reinterpret_cast<TrustLevel*>(level));
        }

    protected:
        Owner& m_owner;
    };
}

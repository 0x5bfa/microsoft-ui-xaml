// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ComObject.h"
#include <winrt/base.h>

namespace DirectUI
{
    // The generated interface methods use the lifetime and identity of their owning event object.
    template <typename Derived, typename Interface, typename Owner>
    class RuntimeEventInterface : public winrt::impl::producer<Derived, Interface>
    {
    public:
        using InterfaceType = Interface;

        explicit RuntimeEventInterface(Owner& owner) noexcept : m_owner(owner) {}

        struct abi_guard
        {
            explicit abi_guard(RuntimeEventInterface& abi)
            {
                abi.m_owner.CheckReadable();
            }
        };

        int32_t __stdcall QueryInterface(winrt::guid const& iid, void** value) noexcept
        {
            return m_owner.QueryInterface(iid, value);
        }

        uint32_t __stdcall AddRef() noexcept
        {
            return m_owner.AddRef();
        }

        uint32_t __stdcall Release() noexcept
        {
            return m_owner.Release();
        }

        int32_t __stdcall GetIids(winrt::impl::count_type* count, winrt::impl::guid_type** iids) noexcept
        {
            return m_owner.GetIids(count, iids);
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

    template <typename Event, typename... Args>
    _Check_return_ HRESULT CreateRuntimeEvent(_Outptr_ IInspectable** eventArgs, Args&&... args)
    {
        *eventArgs = nullptr;

        // Hold the initial COM reference while initializing the reference-tracker state.
        using ComEvent = ctl::ComObject<Event>;
        ctl::ComPtr<IInspectable> instance;
        auto* object = ComEvent::ConstructInPlace(::operator new(sizeof(ComEvent)), nullptr, std::forward<Args>(args)...);
        instance.Attach(static_cast<ctl::ComBase*>(object));
        IFC_RETURN(ctl::ComObjectBase::CreateInstanceBase(object));

        *eventArgs = instance.Detach();
        return S_OK;
    }
}

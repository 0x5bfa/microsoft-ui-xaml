// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ComObject.h"
#include "../WinRT/RuntimeInterface.h"

namespace DirectUI
{
    template <typename Derived, typename Interface, typename Owner>
    class RuntimeEventInterface : public RuntimeInterface<Derived, Interface, Owner>
    {
        using Base = RuntimeInterface<Derived, Interface, Owner>;

    public:
        using Base::Base;

        struct abi_guard
        {
            explicit abi_guard(RuntimeEventInterface& abi)
            {
                abi.m_owner.CheckReadable();
            }
        };
    };

    template <typename Event, typename... Args>
    _Check_return_ HRESULT CreateRuntimeEventInstance(_Outptr_ Event** eventArgs, Args&&... args)
    {
        *eventArgs = nullptr;

        // Hold the initial COM reference while initializing the reference-tracker state.
        using ComEvent = ctl::ComObject<Event>;
        ctl::ComPtr<Event> instance;
        auto* object = ComEvent::ConstructInPlace(::operator new(sizeof(ComEvent)), nullptr, std::forward<Args>(args)...);
        instance.Attach(object);
        IFC_RETURN(ctl::ComObjectBase::CreateInstanceBase(object));

        *eventArgs = instance.Detach();
        return S_OK;
    }

    template <typename Event, typename... Args>
    _Check_return_ HRESULT CreateRuntimeEvent(_Outptr_ IInspectable** eventArgs, Args&&... args)
    {
        *eventArgs = nullptr;
        ctl::ComPtr<Event> instance;
        IFC_RETURN(CreateRuntimeEventInstance(instance.ReleaseAndGetAddressOf(), std::forward<Args>(args)...));
        *eventArgs = static_cast<ctl::ComBase*>(instance.Detach());
        return S_OK;
    }
}

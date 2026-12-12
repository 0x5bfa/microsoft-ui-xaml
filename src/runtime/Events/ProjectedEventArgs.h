// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WeakReferenceSource.h"
#include "RuntimeEventInterface.h"

namespace DirectUI
{
    template <typename RuntimeClass, typename AbiInterface, template <typename> class Properties>
    class ProjectedEventArgs : public ctl::WeakReferenceSource
    {
    public:
        using RuntimeType = RuntimeClass;
        using Interface = winrt::default_interface<RuntimeClass>;

    private:
        static_assert(winrt::guid_of<Interface>() == winrt::guid{ __uuidof(AbiInterface) });

        BEGIN_INTERFACE_MAP(ProjectedEventArgs, ctl::WeakReferenceSource)
            INTERFACE_ENTRY(ProjectedEventArgs, AbiInterface)
        END_INTERFACE_MAP(ProjectedEventArgs, ctl::WeakReferenceSource)

    public:
        template <typename... Args>
        explicit ProjectedEventArgs(Args&&... args) : m_properties(*this, std::forward<Args>(args)...)
        {
        }

        const Properties<ProjectedEventArgs>& GetProperties() const noexcept { return m_properties; }

        void CheckReadable() const
        {
            winrt::check_hresult(CheckThread());
            if (m_closed)
            {
                winrt::throw_hresult(RO_E_CLOSED);
            }
        }

        _Check_return_ HRESULT EndShutdown() override
        {
            m_closed = true;
            return S_OK;
        }

    protected:
        HRESULT QueryInterfaceImpl(REFIID iid, _Outptr_ void** value) override
        {
            if (InlineIsEqualGUID(iid, __uuidof(AbiInterface)))
            {
                *value = winrt::to_abi<Interface>(&m_properties);
                AddRefOuter();
                return S_OK;
            }
            return ctl::WeakReferenceSource::QueryInterfaceImpl(iid, value);
        }

        HRESULT GetRuntimeClassNameImpl(_Out_ HSTRING* className) override
        {
            constexpr auto name = winrt::name_of<RuntimeClass>();
            IFC_RETURN(WindowsCreateString(name.data(), static_cast<UINT32>(name.size()), className));
            return S_OK;
        }

    private:
        bool m_closed = false;
        Properties<ProjectedEventArgs> m_properties;
    };
}

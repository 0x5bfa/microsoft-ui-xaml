// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "SizeChangedEventArgs.h"
#include "RoutedEventArgs.g.h"

#undef WINRT_LEAN_AND_MEAN
#include <winrt/Microsoft.UI.Xaml.h>
#include "RuntimeEventInterface.h"

namespace DirectUI
{
    namespace
    {
        using ProjectedEvent = winrt::Microsoft::UI::Xaml::SizeChangedEventArgs;
        using ProjectedInterface = winrt::Microsoft::UI::Xaml::ISizeChangedEventArgs;
        static_assert(winrt::guid_of<ProjectedEvent>() == winrt::guid{ __uuidof(xaml::ISizeChangedEventArgs) });

        class SizeChangedEventArgs : public RoutedEventArgs
        {
            class Abi final : public RuntimeEventInterface<Abi, ProjectedInterface, SizeChangedEventArgs>
            {
            public:
                using RuntimeEventInterface::RuntimeEventInterface;

                winrt::Windows::Foundation::Size PreviousSize() const noexcept { return m_owner.m_previousSize; }
                winrt::Windows::Foundation::Size NewSize() const noexcept { return m_owner.m_newSize; }
            };

            BEGIN_INTERFACE_MAP(SizeChangedEventArgs, RoutedEventArgs)
                INTERFACE_ENTRY(SizeChangedEventArgs, xaml::ISizeChangedEventArgs)
            END_INTERFACE_MAP(SizeChangedEventArgs, RoutedEventArgs)

        public:
            SizeChangedEventArgs(const XSIZEF& previousSize, const XSIZEF& newSize)
                : m_previousSize{ previousSize.width, previousSize.height }
                , m_newSize{ newSize.width, newSize.height }
            {
            }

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
                IFC_RETURN(RoutedEventArgs::EndShutdown());
                return S_OK;
            }

        protected:
            HRESULT QueryInterfaceImpl(REFIID iid, _Outptr_ void** value) override
            {
                if (InlineIsEqualGUID(iid, __uuidof(xaml::ISizeChangedEventArgs)))
                {
                    *value = winrt::to_abi<ProjectedInterface>(&m_abi);
                    AddRefOuter();
                    return S_OK;
                }
                return RoutedEventArgs::QueryInterfaceImpl(iid, value);
            }

            HRESULT GetRuntimeClassNameImpl(_Out_ HSTRING* className) override
            {
                constexpr auto name = winrt::name_of<ProjectedEvent>();
                IFC_RETURN(WindowsCreateString(name.data(), static_cast<UINT32>(name.size()), className));
                return S_OK;
            }

        private:
            const winrt::Windows::Foundation::Size m_previousSize;
            const winrt::Windows::Foundation::Size m_newSize;
            bool m_closed = false;
            Abi m_abi{ *this };
        };
    }

    _Check_return_ HRESULT CreateSizeChangedEventArgs(
        const XSIZEF& previousSize, const XSIZEF& newSize, _Outptr_ xaml::ISizeChangedEventArgs** eventArgs)
    {
        *eventArgs = nullptr;
        ctl::ComPtr<IInspectable> instance;
        IFC_RETURN(CreateRuntimeEvent<SizeChangedEventArgs>(instance.ReleaseAndGetAddressOf(), previousSize, newSize));
        IFC_RETURN(instance.CopyTo(eventArgs));
        return S_OK;
    }

    _Check_return_ IActivationFactory* CreateActivationFactory_SizeChangedEventArgs()
    {
        return ctl::ActivationFactoryCreator<ctl::AbstractActivationFactory>::CreateActivationFactory();
    }
}

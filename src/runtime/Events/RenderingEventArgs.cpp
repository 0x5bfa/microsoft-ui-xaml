// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "RenderingEventArgs.h"
#include "WeakReferenceSource.h"

#undef WINRT_LEAN_AND_MEAN
#include <winrt/Microsoft.UI.Xaml.Media.h>

namespace DirectUI
{
    namespace
    {
        using RenderingEventArgsInterface = winrt::Microsoft::UI::Xaml::Media::IRenderingEventArgs;
        static_assert(winrt::guid_of<RenderingEventArgsInterface>() == winrt::guid{ __uuidof(xaml_media::IRenderingEventArgs) });

        class RenderingEventArgs : public ctl::WeakReferenceSource
        {
            INSPECTABLE_CLASS(L"Microsoft.UI.Xaml.Media.RenderingEventArgs");

            BEGIN_INTERFACE_MAP(RenderingEventArgs, ctl::WeakReferenceSource)
                INTERFACE_ENTRY(RenderingEventArgs, xaml_media::IRenderingEventArgs)
            END_INTERFACE_MAP(RenderingEventArgs, ctl::WeakReferenceSource)

            // The generated producer forwards identity and reference operations to the event object.
            class Abi : public winrt::impl::producer<Abi, RenderingEventArgsInterface>
            {
            public:
                explicit Abi(RenderingEventArgs& owner) noexcept : m_owner(owner) {}

                struct abi_guard
                {
                    explicit abi_guard(Abi& abi)
                    {
                        winrt::check_hresult(abi.m_owner.CheckThread());
                        if (abi.m_owner.m_closed)
                        {
                            winrt::throw_hresult(RO_E_CLOSED);
                        }
                    }
                };

                int32_t QueryInterface(winrt::guid const& iid, void** value) noexcept
                {
                    return m_owner.QueryInterface(iid, value);
                }

                uint32_t AddRef() noexcept
                {
                    return m_owner.AddRef();
                }

                uint32_t Release() noexcept
                {
                    return m_owner.Release();
                }

                int32_t GetIids(winrt::impl::count_type* count, winrt::impl::guid_type** iids) noexcept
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

                winrt::Windows::Foundation::TimeSpan RenderingTime() const noexcept
                {
                    return winrt::Windows::Foundation::TimeSpan{ m_owner.m_renderingTime.Duration };
                }

            private:
                RenderingEventArgs& m_owner;
            };

        public:
            explicit RenderingEventArgs(wf::TimeSpan renderingTime) noexcept
                : m_renderingTime(renderingTime)
            {
            }

            _Check_return_ HRESULT EndShutdown() override
            {
                m_closed = true;
                return S_OK;
            }

        private:
            HRESULT QueryInterfaceImpl(REFIID iid, _Outptr_ void** value) override
            {
                if (InlineIsEqualGUID(iid, __uuidof(xaml_media::IRenderingEventArgs)))
                {
                    *value = winrt::to_abi<RenderingEventArgsInterface>(&m_abi);
                    AddRefOuter();
                    return S_OK;
                }

                return ctl::WeakReferenceSource::QueryInterfaceImpl(iid, value);
            }

            Abi m_abi{ *this };
            const wf::TimeSpan m_renderingTime;
            bool m_closed = false;
        };
    }

    _Check_return_ HRESULT CreateRenderingEventArgs(wf::TimeSpan renderingTime, _Outptr_ IInspectable** eventArgs)
    {
        *eventArgs = nullptr;

        // Hold the initial reference throughout the reference-tracker registration.
        using ComEvent = ctl::ComObject<RenderingEventArgs>;
        ctl::ComPtr<IInspectable> instance;
        auto* object = ComEvent::ConstructInPlace(::operator new(sizeof(ComEvent)), nullptr, renderingTime);
        instance.Attach(static_cast<ctl::ComBase*>(object));
        IFC_RETURN(ctl::ComObjectBase::CreateInstanceBase(object));

        *eventArgs = instance.Detach();
        return S_OK;
    }

    _Check_return_ IActivationFactory* CreateActivationFactory_RenderingEventArgs()
    {
        return ctl::ActivationFactoryCreator<ctl::AbstractActivationFactory>::CreateActivationFactory();
    }
}

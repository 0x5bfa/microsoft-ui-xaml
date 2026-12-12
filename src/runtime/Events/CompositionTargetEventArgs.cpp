// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "CompositionTargetEventArgs.h"
#include "WeakReferenceSource.h"

#undef WINRT_LEAN_AND_MEAN
#include <winrt/Microsoft.UI.Xaml.Media.h>

namespace DirectUI
{
    namespace
    {
        namespace media = winrt::Microsoft::UI::Xaml::Media;

        class FrameEventArgs : public ctl::WeakReferenceSource
        {
        public:
            explicit FrameEventArgs(wf::TimeSpan time) noexcept : m_time(time.Duration) {}

            void CheckReadable() const
            {
                winrt::check_hresult(CheckThread());
                if (m_closed)
                {
                    winrt::throw_hresult(RO_E_CLOSED);
                }
            }

            winrt::Windows::Foundation::TimeSpan Time() const noexcept
            {
                return m_time;
            }

            _Check_return_ HRESULT EndShutdown() override
            {
                m_closed = true;
                return S_OK;
            }

        private:
            const winrt::Windows::Foundation::TimeSpan m_time;
            bool m_closed = false;
        };

        // The generated interface methods use the lifetime and identity of their owning event object.
        template <typename Derived, typename Interface>
        class FrameEventArgsAbi : public winrt::impl::producer<Derived, Interface>
        {
        public:
            using InterfaceType = Interface;

            explicit FrameEventArgsAbi(FrameEventArgs& owner) noexcept : m_owner(owner) {}

            struct abi_guard
            {
                explicit abi_guard(FrameEventArgsAbi& abi)
                {
                    abi.m_owner.CheckReadable();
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

        protected:
            FrameEventArgs& m_owner;
        };

        class RenderingEventArgsAbi final : public FrameEventArgsAbi<RenderingEventArgsAbi, media::IRenderingEventArgs>
        {
        public:
            using FrameEventArgsAbi::FrameEventArgsAbi;
            using MetadataClass = media::RenderingEventArgs;
            using AbiInterface = xaml_media::IRenderingEventArgs;

            winrt::Windows::Foundation::TimeSpan RenderingTime() const noexcept
            {
                return m_owner.Time();
            }
        };

        class RenderedEventArgsAbi final : public FrameEventArgsAbi<RenderedEventArgsAbi, media::IRenderedEventArgs>
        {
        public:
            using FrameEventArgsAbi::FrameEventArgsAbi;
            using MetadataClass = media::RenderedEventArgs;
            using AbiInterface = xaml_media::IRenderedEventArgs;

            winrt::Windows::Foundation::TimeSpan FrameDuration() const noexcept
            {
                return m_owner.Time();
            }
        };

        template <typename Abi>
        class CompositionTargetEventArgs : public FrameEventArgs
        {
            using AbiInterface = typename Abi::AbiInterface;
            using Interface = typename Abi::InterfaceType;
            static_assert(winrt::guid_of<Interface>() == winrt::guid{ __uuidof(AbiInterface) });

            BEGIN_INTERFACE_MAP(CompositionTargetEventArgs, FrameEventArgs)
                INTERFACE_ENTRY(CompositionTargetEventArgs, AbiInterface)
            END_INTERFACE_MAP(CompositionTargetEventArgs, FrameEventArgs)

        public:
            explicit CompositionTargetEventArgs(wf::TimeSpan time) noexcept : FrameEventArgs(time) {}

        protected:
            HRESULT QueryInterfaceImpl(REFIID iid, _Outptr_ void** value) override
            {
                if (InlineIsEqualGUID(iid, __uuidof(AbiInterface)))
                {
                    *value = winrt::to_abi<Interface>(&m_abi);
                    AddRefOuter();
                    return S_OK;
                }

                return FrameEventArgs::QueryInterfaceImpl(iid, value);
            }

            HRESULT GetRuntimeClassNameImpl(_Out_ HSTRING* className) override
            {
                constexpr auto name = winrt::name_of<typename Abi::MetadataClass>();
                return WindowsCreateString(name.data(), static_cast<UINT32>(name.size()), className);
            }

        private:
            Abi m_abi{ *this };
        };

        template <typename Abi>
        _Check_return_ HRESULT CreateFrameEventArgs(wf::TimeSpan time, _Outptr_ IInspectable** eventArgs)
        {
            *eventArgs = nullptr;

            using ComEvent = ctl::ComObject<CompositionTargetEventArgs<Abi>>;
            ctl::ComPtr<IInspectable> instance;
            auto* object = ComEvent::ConstructInPlace(::operator new(sizeof(ComEvent)), nullptr, time);
            instance.Attach(static_cast<ctl::ComBase*>(object));
            IFC_RETURN(ctl::ComObjectBase::CreateInstanceBase(object));

            *eventArgs = instance.Detach();
            return S_OK;
        }
    }

    _Check_return_ HRESULT CreateRenderingEventArgs(wf::TimeSpan renderingTime, _Outptr_ IInspectable** eventArgs)
    {
        IFC_RETURN(CreateFrameEventArgs<RenderingEventArgsAbi>(renderingTime, eventArgs));
        return S_OK;
    }

    _Check_return_ HRESULT CreateRenderedEventArgs(wf::TimeSpan frameDuration, _Outptr_ IInspectable** eventArgs)
    {
        IFC_RETURN(CreateFrameEventArgs<RenderedEventArgsAbi>(frameDuration, eventArgs));
        return S_OK;
    }

    _Check_return_ IActivationFactory* CreateActivationFactory_RenderingEventArgs()
    {
        return ctl::ActivationFactoryCreator<ctl::AbstractActivationFactory>::CreateActivationFactory();
    }

    _Check_return_ IActivationFactory* CreateActivationFactory_RenderedEventArgs()
    {
        return ctl::ActivationFactoryCreator<ctl::AbstractActivationFactory>::CreateActivationFactory();
    }
}

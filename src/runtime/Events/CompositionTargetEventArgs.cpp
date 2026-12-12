// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "CompositionTargetEventArgs.h"
#include "WeakReferenceSource.h"

#undef WINRT_LEAN_AND_MEAN
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include "RuntimeEventInterface.h"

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

        class RenderingEventArgsAbi final : public RuntimeEventInterface<RenderingEventArgsAbi, media::IRenderingEventArgs, FrameEventArgs>
        {
        public:
            using RuntimeEventInterface::RuntimeEventInterface;
            using MetadataClass = media::RenderingEventArgs;
            using AbiInterface = xaml_media::IRenderingEventArgs;

            winrt::Windows::Foundation::TimeSpan RenderingTime() const noexcept
            {
                return m_owner.Time();
            }
        };

        class RenderedEventArgsAbi final : public RuntimeEventInterface<RenderedEventArgsAbi, media::IRenderedEventArgs, FrameEventArgs>
        {
        public:
            using RuntimeEventInterface::RuntimeEventInterface;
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
                IFC_RETURN(WindowsCreateString(name.data(), static_cast<UINT32>(name.size()), className));
                return S_OK;
            }

        private:
            Abi m_abi{ *this };
        };
    }

    _Check_return_ HRESULT CreateRenderingEventArgs(wf::TimeSpan renderingTime, _Outptr_ IInspectable** eventArgs)
    {
        IFC_RETURN(CreateRuntimeEvent<CompositionTargetEventArgs<RenderingEventArgsAbi>>(eventArgs, renderingTime));
        return S_OK;
    }

    _Check_return_ HRESULT CreateRenderedEventArgs(wf::TimeSpan frameDuration, _Outptr_ IInspectable** eventArgs)
    {
        IFC_RETURN(CreateRuntimeEvent<CompositionTargetEventArgs<RenderedEventArgsAbi>>(eventArgs, frameDuration));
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

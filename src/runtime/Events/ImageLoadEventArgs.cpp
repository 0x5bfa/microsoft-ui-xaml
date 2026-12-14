// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "ImageLoadEventArgs.h"

#include "WinRT/RuntimeInterface.h"
#include <winrt/Microsoft.UI.Xaml.Media.Imaging.h>
#include "ProjectedEventArgs.h"

namespace DirectUI
{
    namespace
    {
        namespace media = winrt::Microsoft::UI::Xaml::Media;
        namespace imaging = winrt::Microsoft::UI::Xaml::Media::Imaging;

        template <typename Event>
        class EmptyProperties final : public RuntimeEventInterface<EmptyProperties<Event>, typename Event::Interface, Event>
        {
            using Base = RuntimeEventInterface<EmptyProperties<Event>, typename Event::Interface, Event>;

        public:
            using Base::Base;
        };

        template <typename Event>
        class ImageLoadProperties final : public RuntimeEventInterface<ImageLoadProperties<Event>, typename Event::Interface, Event>
        {
            using Base = RuntimeEventInterface<ImageLoadProperties<Event>, typename Event::Interface, Event>;
            using StatusType = decltype(std::declval<typename Event::RuntimeType>().Status());

        public:
            ImageLoadProperties(Event& event, StatusType status) noexcept : Base(event), m_status(status) {}

            StatusType Status() const noexcept { return m_status; }

        private:
            const StatusType m_status;
        };
    }

    _Check_return_ HRESULT CreateSvgImageSourceOpenedEventArgs(_Outptr_ IInspectable** args)
    {
        using Event = ProjectedEventArgs<imaging::SvgImageSourceOpenedEventArgs,
            ABI::Microsoft::UI::Xaml::Media::Imaging::ISvgImageSourceOpenedEventArgs, EmptyProperties>;
        IFC_RETURN(CreateRuntimeEvent<Event>(args));
        return S_OK;
    }

    _Check_return_ HRESULT CreateSvgImageSourceFailedEventArgs(SvgImageSourceLoadStatus status, _Outptr_ IInspectable** args)
    {
        using Event = ProjectedEventArgs<imaging::SvgImageSourceFailedEventArgs,
            ABI::Microsoft::UI::Xaml::Media::Imaging::ISvgImageSourceFailedEventArgs, ImageLoadProperties>;
        IFC_RETURN(CreateRuntimeEvent<Event>(args, static_cast<imaging::SvgImageSourceLoadStatus>(status)));
        return S_OK;
    }

    _Check_return_ HRESULT CreateLoadedImageSourceLoadCompletedEventArgs(LoadedImageSourceLoadStatus status, _Outptr_ IInspectable** args)
    {
        using Event = ProjectedEventArgs<media::LoadedImageSourceLoadCompletedEventArgs,
            xaml_media::ILoadedImageSourceLoadCompletedEventArgs, ImageLoadProperties>;
        IFC_RETURN(CreateRuntimeEvent<Event>(args, static_cast<media::LoadedImageSourceLoadStatus>(status)));
        return S_OK;
    }

    _Check_return_ IActivationFactory* CreateActivationFactory_SvgImageSourceOpenedEventArgs()
    {
        return ctl::ActivationFactoryCreator<ctl::AbstractActivationFactory>::CreateActivationFactory();
    }

    _Check_return_ IActivationFactory* CreateActivationFactory_SvgImageSourceFailedEventArgs()
    {
        return ctl::ActivationFactoryCreator<ctl::AbstractActivationFactory>::CreateActivationFactory();
    }

    _Check_return_ IActivationFactory* CreateActivationFactory_LoadedImageSourceLoadCompletedEventArgs()
    {
        return ctl::ActivationFactoryCreator<ctl::AbstractActivationFactory>::CreateActivationFactory();
    }
}

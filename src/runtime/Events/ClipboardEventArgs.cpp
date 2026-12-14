// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "ClipboardEventArgs.h"
#include "eventmgr.h"

#include "WinRT/RuntimeInterface.h"
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include "ProjectedEventArgs.h"

namespace DirectUI
{
    namespace
    {
        namespace controls = winrt::Microsoft::UI::Xaml::Controls;

        template <typename Event>
        class ClipboardProperties final : public RuntimeEventInterface<ClipboardProperties<Event>, typename Event::Interface, Event>
        {
            using Base = RuntimeEventInterface<ClipboardProperties<Event>, typename Event::Interface, Event>;

        public:
            using Base::Base;

            bool Handled() const noexcept { return m_handled; }
            void Handled(bool handled) noexcept { m_handled = handled; }

        private:
            bool m_handled = false;
        };

        template <typename RuntimeClass, typename AbiInterface>
        bool RaiseClipboardEvent(CDependencyObject& sender, KnownEventIndex event)
        {
            auto* eventManager = sender.GetContext()->GetEventManager();
            if (!eventManager || event == KnownEventIndex::UnknownType_UnknownEvent)
            {
                return false;
            }

            using Event = ProjectedEventArgs<RuntimeClass, AbiInterface, ClipboardProperties>;
            ctl::ComPtr<Event> args;
            if (FAILED(CreateRuntimeEventInstance(args.ReleaseAndGetAddressOf())))
            {
                return false;
            }

            eventManager->RaiseRuntimeEvent(EventHandle(event), &sender, ctl::as_iinspectable(args.Get()), true /* raiseSync */);
            return args->GetProperties().Handled();
        }
    }

    bool RaiseClipboardCopyEvent(CDependencyObject& sender, KnownEventIndex event)
    {
        return RaiseClipboardEvent<controls::TextControlCopyingToClipboardEventArgs,
            xaml_controls::ITextControlCopyingToClipboardEventArgs>(sender, event);
    }

    bool RaiseClipboardCutEvent(CDependencyObject& sender, KnownEventIndex event)
    {
        return RaiseClipboardEvent<controls::TextControlCuttingToClipboardEventArgs,
            xaml_controls::ITextControlCuttingToClipboardEventArgs>(sender, event);
    }

    bool RaiseClipboardPasteEvent(CDependencyObject& sender, KnownEventIndex event)
    {
        return RaiseClipboardEvent<controls::TextControlPasteEventArgs,
            xaml_controls::ITextControlPasteEventArgs>(sender, event);
    }

    _Check_return_ IActivationFactory* CreateActivationFactory_TextControlCopyingToClipboardEventArgs()
    {
        return ctl::ActivationFactoryCreator<ctl::AbstractActivationFactory>::CreateActivationFactory();
    }

    _Check_return_ IActivationFactory* CreateActivationFactory_TextControlCuttingToClipboardEventArgs()
    {
        return ctl::ActivationFactoryCreator<ctl::AbstractActivationFactory>::CreateActivationFactory();
    }

    _Check_return_ IActivationFactory* CreateActivationFactory_TextControlPasteEventArgs()
    {
        return ctl::ActivationFactoryCreator<ctl::AbstractActivationFactory>::CreateActivationFactory();
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "ClipboardEventArgs.h"
#include "WeakReferenceSource.h"
#include "eventmgr.h"

#undef WINRT_LEAN_AND_MEAN
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include "RuntimeEventInterface.h"

namespace DirectUI
{
    namespace
    {
        namespace controls = winrt::Microsoft::UI::Xaml::Controls;

        template <typename RuntimeClass, typename AbiInterface>
        class ClipboardEventArgs : public ctl::WeakReferenceSource
        {
            using Interface = winrt::default_interface<RuntimeClass>;
            static_assert(winrt::guid_of<Interface>() == winrt::guid{ __uuidof(AbiInterface) });

            class Abi final : public RuntimeEventInterface<Abi, Interface, ClipboardEventArgs>
            {
                using Base = RuntimeEventInterface<Abi, Interface, ClipboardEventArgs>;

            public:
                using Base::Base;

                bool Handled() const noexcept { return this->m_owner.m_handled; }
                void Handled(bool handled) noexcept { this->m_owner.m_handled = handled; }
            };

            BEGIN_INTERFACE_MAP(ClipboardEventArgs, ctl::WeakReferenceSource)
                INTERFACE_ENTRY(ClipboardEventArgs, AbiInterface)
            END_INTERFACE_MAP(ClipboardEventArgs, ctl::WeakReferenceSource)

        public:
            void CheckReadable() const
            {
                winrt::check_hresult(CheckThread());
                if (m_closed)
                {
                    winrt::throw_hresult(RO_E_CLOSED);
                }
            }

            bool IsHandled() const noexcept { return m_handled; }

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
                    *value = winrt::to_abi<Interface>(&m_abi);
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
            bool m_handled = false;
            bool m_closed = false;
            Abi m_abi{ *this };
        };

        template <typename RuntimeClass, typename AbiInterface>
        bool RaiseClipboardEvent(CDependencyObject& sender, KnownEventIndex event)
        {
            auto* eventManager = sender.GetContext()->GetEventManager();
            if (!eventManager || event == KnownEventIndex::UnknownType_UnknownEvent)
            {
                return false;
            }

            using Event = ClipboardEventArgs<RuntimeClass, AbiInterface>;
            ctl::ComPtr<Event> args;
            if (FAILED(CreateRuntimeEventInstance(args.ReleaseAndGetAddressOf())))
            {
                return false;
            }

            eventManager->RaiseRuntimeEvent(EventHandle(event), &sender, ctl::as_iinspectable(args.Get()), true /* raiseSync */);
            return args->IsHandled();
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

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "ButtonBase.h"
#include "Button.h"
#include "AppBarButton.g.h"
#include "ButtonAutomationPeer.g.h"
#include "FlyoutBase.h"
#include "RuntimeControlObject.h"

#undef WINRT_LEAN_AND_MEAN
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include "WinRT/RuntimeInterface.h"

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace
{
    namespace controls = winrt::Microsoft::UI::Xaml::Controls;
    namespace primitives = winrt::Microsoft::UI::Xaml::Controls::Primitives;
    static_assert(winrt::guid_of<controls::Button>() == winrt::guid{ __uuidof(xaml_controls::IButton) });

    class ButtonInterface final : public RuntimeInterface<ButtonInterface, controls::IButton, Button>
    {
    public:
        using RuntimeInterface::RuntimeInterface;

        struct abi_guard
        {
            explicit abi_guard(ButtonInterface const&) noexcept {}
        };

        primitives::FlyoutBase Flyout() const
        {
            primitives::FlyoutBase flyout{ nullptr };
            winrt::check_hresult(m_owner.get_Flyout(
                reinterpret_cast<xaml_primitives::IFlyoutBase**>(winrt::put_abi(flyout))));
            return flyout;
        }

        void Flyout(primitives::FlyoutBase const& flyout) const
        {
            winrt::check_hresult(m_owner.put_Flyout(
                static_cast<xaml_primitives::IFlyoutBase*>(winrt::get_abi(flyout))));
        }
    };

    template <typename T>
    class ButtonWithInterface : public T
    {
    protected:
        xaml_controls::IButton* GetButtonInterfaceNoRef() override
        {
            return reinterpret_cast<xaml_controls::IButton*>(winrt::to_abi<controls::IButton>(&m_buttonInterface));
        }

    private:
        ButtonInterface m_buttonInterface{ *this };
    };

    class ButtonFactory : public ctl::BetterAggregableCoreObjectActivationFactory
        , public xaml_controls::IButtonFactory
        , public xaml_controls::IButtonStatics
    {
        BEGIN_INTERFACE_MAP(ButtonFactory, ctl::BetterAggregableCoreObjectActivationFactory)
            INTERFACE_ENTRY(ButtonFactory, xaml_controls::IButtonFactory)
            INTERFACE_ENTRY(ButtonFactory, xaml_controls::IButtonStatics)
        END_INTERFACE_MAP(ButtonFactory, ctl::BetterAggregableCoreObjectActivationFactory)

    public:
        IFACEMETHODIMP CreateInstance(
            _In_opt_ IInspectable* outer, _Outptr_ IInspectable** inner, _Outptr_ xaml_controls::IButton** instance) override
        {
#if DBG
            ASSERT(MetadataAPI::GetClassInfoByIndex(GetTypeIndex())->GetGuid() == __uuidof(xaml_controls::IButton));
#endif
            IFC_RETURN(ctl::ValidateFactoryCreateInstanceWithBetterAggregableCoreObjectActivationFactory(
                outer, inner, reinterpret_cast<IUnknown**>(instance), GetTypeIndex(), false /* isFreeThreaded */));
            return S_OK;
        }

        IFACEMETHODIMP get_FlyoutProperty(_Out_ xaml::IDependencyProperty** value) override
        {
            IFC_RETURN(MetadataAPI::GetIDependencyProperty(KnownPropertyIndex::Button_Flyout, value));
            return S_OK;
        }

    protected:
        KnownTypeIndex GetTypeIndex() const override { return KnownTypeIndex::Button; }

        HRESULT QueryInterfaceImpl(REFIID iid, _Outptr_ void** value) override
        {
            if (InlineIsEqualGUID(iid, __uuidof(xaml_controls::IButtonFactory)))
            {
                *value = static_cast<xaml_controls::IButtonFactory*>(this);
            }
            else if (InlineIsEqualGUID(iid, __uuidof(xaml_controls::IButtonStatics)))
            {
                *value = static_cast<xaml_controls::IButtonStatics*>(this);
            }
            else
            {
                return ctl::BetterAggregableCoreObjectActivationFactory::QueryInterfaceImpl(iid, value);
            }
            AddRefOuter();
            return S_OK;
        }
    };
}

namespace DirectUI
{
    _Check_return_ IActivationFactory* CreateActivationFactory_Button()
    {
        return ctl::ActivationFactoryCreator<ButtonFactory>::CreateActivationFactory();
    }
}

_Check_return_ HRESULT CButtonBase::CreateButton(_Outptr_ CDependencyObject** object, _In_ CREATEPARAMETERS* parameters)
{
    using RuntimeButton = RuntimeControlObject<CButtonBase, ButtonWithInterface<Button>>;
    IFC_RETURN(RuntimeButton::Create(object, parameters, KnownTypeIndex::Button));
    return S_OK;
}

_Check_return_ HRESULT CButtonBase::CreateAppBarButton(_Outptr_ CDependencyObject** object, _In_ CREATEPARAMETERS* parameters)
{
    using RuntimeAppBarButton = RuntimeControlObject<CButtonBase, ButtonWithInterface<AppBarButton>>;
    IFC_RETURN(RuntimeAppBarButton::Create(object, parameters, KnownTypeIndex::AppBarButton));
    return S_OK;
}

void CButtonBase::SuppressFlyoutOpening()
{
    ASSERT(OfTypeByIndex<KnownTypeIndex::Button>());
    // Input can reach a native-created button before its WinRT identity is published.
    const auto lifetime = GetRuntimeControlLifetime();
    if (lifetime)
    {
        static_cast<Button&>(lifetime->Object()).m_suppressFlyoutOpening = true;
    }
}

HRESULT Button::QueryInterfaceImpl(REFIID iid, _Outptr_ void** value)
{
    if (InlineIsEqualGUID(iid, __uuidof(Button)))
    {
        *value = this;
    }
    else if (InlineIsEqualGUID(iid, __uuidof(xaml_controls::IButton)))
    {
        *value = GetButtonInterfaceNoRef();
    }
    else
    {
        return ButtonBase::QueryInterfaceImpl(iid, value);
    }
    AddRefOuter();
    return S_OK;
}

HRESULT Button::GetRuntimeClassNameImpl(_Out_ HSTRING* className)
{
    constexpr auto name = winrt::name_of<controls::Button>();
    IFC_RETURN(WindowsCreateString(name.data(), static_cast<UINT32>(name.size()), className));
    return S_OK;
}

Button* Button::FromInterfaceNoRef(_In_opt_ xaml_controls::IButton* value)
{
    // The caller retains the COM reference to the same runtime object.
    ctl::ComPtr<Button> button;
    if (value)
    {
        VERIFYHR(ctl::do_query_interface(button, value));
    }
    return button.Get();
}

_Check_return_ HRESULT Button::get_Flyout(_Outptr_result_maybenull_ xaml_primitives::IFlyoutBase** value)
{
    IFC_RETURN(GetValueByKnownIndex(KnownPropertyIndex::Button_Flyout, value));
    return S_OK;
}

_Check_return_ HRESULT Button::put_Flyout(_In_opt_ xaml_primitives::IFlyoutBase* value)
{
    IFC_RETURN(DefaultStrictApiCheck(this));
    IFC_RETURN(SetValueByKnownIndex(KnownPropertyIndex::Button_Flyout, value));
    return S_OK;
}

// Change to the correct visual state for the button.
_Check_return_ HRESULT Button::ChangeVisualState(
    // true to use transitions when updating the visual state, false
    // to snap directly to the new visual state.
    _In_ bool bUseTransitions)
{
    HRESULT hr = S_OK;
    BOOLEAN bIsEnabled = FALSE;
    BOOLEAN bIsPressed = FALSE;
    BOOLEAN bIsPointerOver = FALSE;
    BOOLEAN bIgnored = FALSE;
    xaml::FocusState focusState = xaml::FocusState_Unfocused;

    IFC(get_IsEnabled(&bIsEnabled));
    IFC(get_IsPressed(&bIsPressed));
    IFC(get_IsPointerOver(&bIsPointerOver));
    IFC(get_FocusState(&focusState));

    if (!bIsEnabled)
    {
        IFC(GoToState(bUseTransitions, L"Disabled", &bIgnored));
    }
    else if (bIsPressed)
    {
        IFC(GoToState(bUseTransitions, L"Pressed", &bIgnored));
    }
    else if (bIsPointerOver)
    {
        IFC(GoToState(bUseTransitions, L"PointerOver", &bIgnored));
    }
    else
    {
        IFC(GoToState(bUseTransitions, L"Normal", &bIgnored));
    }

    if (xaml::FocusState_Unfocused != focusState && bIsEnabled)
    {
        if (xaml::FocusState_Pointer == focusState)
        {
            IFC(GoToState(bUseTransitions, L"PointerFocused", &bIgnored));
        }
        else
        {
            IFC(GoToState(bUseTransitions, L"Focused", &bIgnored));
        }
    }
    else
    {
        IFC(GoToState(bUseTransitions, L"Unfocused", &bIgnored));
    }

Cleanup:
    RRETURN(hr);
}

// Raises the Click routed event.
_Check_return_ HRESULT Button::OnClick()
{
    HRESULT hr = S_OK;
    BOOLEAN bAutomationListener = FALSE;
    ctl::ComPtr<xaml_automation_peers::IAutomationPeer> spAutomationPeer;

    IFC(AutomationPeer::ListenerExistsHelper(xaml_automation_peers::AutomationEvents_InvokePatternOnInvoked, &bAutomationListener));
    if (bAutomationListener)
    {
        IFC(GetOrCreateAutomationPeer(&spAutomationPeer));
        if(spAutomationPeer)
        {
            IFC(spAutomationPeer->RaiseAutomationEvent(xaml_automation_peers::AutomationEvents_InvokePatternOnInvoked));
        }
    }

    IFC(ButtonBase::OnClick());

    // If this button has associated Flyout, open it now.
    IFC(OpenAssociatedFlyout());

Cleanup:
    RRETURN(hr);
}

// Create ButtonAutomationPeer to represent the button.
IFACEMETHODIMP Button::OnCreateAutomationPeer(_Outptr_ xaml_automation_peers::IAutomationPeer** ppAutomationPeer)
{
    HRESULT hr = S_OK;
    ctl::ComPtr<xaml_automation_peers::IButtonAutomationPeer> spButtonAutomationPeer;
    ctl::ComPtr<xaml_automation_peers::IButtonAutomationPeerFactory> spButtonAPFactory;
    ctl::ComPtr<IActivationFactory> spActivationFactory;
    ctl::ComPtr<IInspectable> spInner;

    spActivationFactory.Attach(ctl::ActivationFactoryCreator<DirectUI::ButtonAutomationPeerFactory>::CreateActivationFactory());
    IFC(spActivationFactory.As(&spButtonAPFactory));

    IFC(spButtonAPFactory.Cast<ButtonAutomationPeerFactory>()->CreateInstanceWithOwner(GetButtonInterfaceNoRef(),
        NULL,
        &spInner,
        &spButtonAutomationPeer));
    IFC(spButtonAutomationPeer.CopyTo(ppAutomationPeer));

Cleanup:
    RRETURN(hr);
}

IFACEMETHODIMP Button::OnPointerCanceled(_In_ xaml_input::IPointerRoutedEventArgs* args)
{
    m_suppressFlyoutOpening = false;
    IFC_RETURN(ButtonBase::OnPointerCanceled(args));
    return S_OK;
}

IFACEMETHODIMP Button::OnPointerCaptureLost(_In_ xaml_input::IPointerRoutedEventArgs* args)
{
    m_suppressFlyoutOpening = false;
    IFC_RETURN(ButtonBase::OnPointerCaptureLost(args));
    return S_OK;
}

IFACEMETHODIMP Button::OnPointerExited(_In_ xaml_input::IPointerRoutedEventArgs* args)
{
    m_suppressFlyoutOpening = false;
    IFC_RETURN(ButtonBase::OnPointerExited(args));
    return S_OK;
}

// Open the associated Flyout next to the Button.
_Check_return_ HRESULT Button::OpenAssociatedFlyout()
{
    auto resetSuppressionOnExit = wil::scope_exit([this]()
    {
        m_suppressFlyoutOpening = false;
    });

    if (m_bIsDisconnectedFromCore || !m_suppressFlyoutOpening)
    {
        ctl::ComPtr<xaml_primitives::IFlyoutBase> spFlyoutBase;
        IFC_RETURN(get_Flyout(&spFlyoutBase));

        if (spFlyoutBase)
        {
            IFC_RETURN(spFlyoutBase->ShowAt(this));
        }
    }

    return S_OK;
}

_Check_return_ HRESULT Button::OnProcessKeyboardAcceleratorsImplLocal(_In_ xaml_input::IProcessKeyboardAcceleratorEventArgs* pArgs)
{
    ctl::ComPtr<IFlyoutBase> spButtonFlyout;
    IFC_RETURN(get_Flyout(spButtonFlyout.ReleaseAndGetAddressOf()));
    if (spButtonFlyout == nullptr)
    {
        return S_OK;
    }

    IFC_RETURN(spButtonFlyout->TryInvokeKeyboardAccelerator(pArgs));

    return S_OK;
}

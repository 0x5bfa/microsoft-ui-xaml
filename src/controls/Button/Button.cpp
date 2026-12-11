// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "Button.h"
#include "Button.g.h"
#include "ButtonAutomationPeer.g.h"
#include "FlyoutBase.h"
#include <atomic>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace
{
    class ButtonStorage;

    class ButtonCore final : public CButton
    {
    public:
        ButtonCore(ButtonStorage& storage, _In_ CCoreServices* core)
            : CButton(core)
            , m_storage(storage)
        {
            SetUsesInlineFrameworkObject();
        }

        DependencyObject* ConstructInlineFrameworkObject(_In_opt_ IInspectable* outer) override;

    private:
        void DestroyOnFinalRelease() override;

        ButtonStorage& m_storage;
    };

    class ButtonProjection : public Button
    {
    public:
        explicit ButtonProjection(ButtonStorage& storage)
            : m_storage(storage)
        {
        }

    private:
        void DestroyOnFinalRelease() override;

        ButtonStorage& m_storage;
    };

    // The native state and the COM projection share one allocation. Each is destroyed at
    // its existing final-release point, which can occur in either order during shutdown.
    class ButtonStorage final
    {
        using Projection = ctl::ComObject<ButtonProjection>;

    public:
        explicit ButtonStorage(_In_ CCoreServices* core)
            : m_core(*this, core)
        {
        }

        CButton* GetCore() { return &m_core; }

        DependencyObject* ConstructProjection(_In_opt_ IInspectable* outer)
        {
            // The native state may outlive a COM projection and later acquire a new one.
            // The slot must remain unavailable throughout any reentrant initialization or destruction.
            if (m_hasProjection.exchange(true, std::memory_order_acq_rel))
            {
                return nullptr;
            }

            m_liveObjects.fetch_add(1, std::memory_order_relaxed);
            return Projection::ConstructInPlace(&m_projection, outer, *this);
        }

        void DestroyCore()
        {
            m_core.~ButtonCore();
            ReleaseStorage();
        }

        void DestroyProjection()
        {
            m_projection.~Projection();
            m_hasProjection.store(false, std::memory_order_release);
            ReleaseStorage();
        }

    private:
        ~ButtonStorage() {} // The last release has already destroyed both subobjects.

        void ReleaseStorage()
        {
            if (m_liveObjects.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                delete this;
            }
        }

        std::atomic<unsigned int> m_liveObjects{ 1 };
        std::atomic<bool> m_hasProjection{ false };

        // Manage each subobject's lifetime independently of the allocation.
        union { ButtonCore m_core; };
        union { Projection m_projection; };
    };

    DependencyObject* ButtonCore::ConstructInlineFrameworkObject(_In_opt_ IInspectable* outer)
    {
        return m_storage.ConstructProjection(outer);
    }

    void ButtonCore::DestroyOnFinalRelease()
    {
        m_storage.DestroyCore();
    }

    void ButtonProjection::DestroyOnFinalRelease()
    {
        m_storage.DestroyProjection();
    }
}

_Check_return_ HRESULT CButton::Create(_Outptr_ CDependencyObject** ppObject, _In_ CREATEPARAMETERS* pCreate)
{
    if (pCreate->m_value.GetType() == valueString)
    {
        IFC_RETURN(E_NOTIMPL);
    }

    auto storage = new ButtonStorage(pCreate->m_pCore);
    const HRESULT hr = ValidateAndInit(storage->GetCore(), ppObject);
    if (FAILED(hr))
    {
        storage->DestroyCore();
    }
    return hr;
}

_Check_return_ HRESULT CButton::EnterImpl(_In_ CDependencyObject *pNamescopeOwner, _In_ EnterParams params)
{
    CValue value;

    IFC_RETURN(__super::EnterImpl(pNamescopeOwner, params));

    if (IsPropertyDefault(GetPropertyByIndexInline(KnownPropertyIndex::Button_Flyout)))
    {
        return S_OK;
    }
    IFC_RETURN(GetValueByIndex(KnownPropertyIndex::Button_Flyout, &value));
    CFlyoutBase *pFlyoutBase = do_pointer_cast<CFlyoutBase>(value.AsObject());
    if (pFlyoutBase)
    {

        IFC_RETURN(pFlyoutBase->Enter(pNamescopeOwner, params));
    }
    return S_OK;
}

_Check_return_ HRESULT CButton::LeaveImpl(_In_ CDependencyObject *pNamescopeOwner, _In_ LeaveParams params)
{
    CValue value;

    IFC_RETURN(__super::LeaveImpl(pNamescopeOwner, params));

    if (IsPropertyDefault(GetPropertyByIndexInline(KnownPropertyIndex::Button_Flyout)))
    {
        return S_OK;
    }
    IFC_RETURN(GetValueByIndex(KnownPropertyIndex::Button_Flyout, &value));
    CFlyoutBase *pFlyoutBase = do_pointer_cast<CFlyoutBase>(value.AsObject());
    if (pFlyoutBase)
    {

        IFC_RETURN(pFlyoutBase->Leave(pNamescopeOwner, params));
    }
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

    IFC(ButtonGenerated::OnClick());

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

    IFC(spButtonAPFactory.Cast<ButtonAutomationPeerFactory>()->CreateInstanceWithOwner(this,
        NULL,
        &spInner,
        &spButtonAutomationPeer));
    IFC(spButtonAutomationPeer.CopyTo(ppAutomationPeer));

Cleanup:
    RRETURN(hr);
}

IFACEMETHODIMP Button::OnPointerCanceled(_In_ xaml_input::IPointerRoutedEventArgs* args)
{
    ClearFlyoutOpeningSuppression();
    IFC_RETURN(ButtonBase::OnPointerCanceled(args));
    return S_OK;
}

IFACEMETHODIMP Button::OnPointerCaptureLost(_In_ xaml_input::IPointerRoutedEventArgs* args)
{
    ClearFlyoutOpeningSuppression();
    IFC_RETURN(ButtonBase::OnPointerCaptureLost(args));
    return S_OK;
}

IFACEMETHODIMP Button::OnPointerExited(_In_ xaml_input::IPointerRoutedEventArgs* args)
{
    ClearFlyoutOpeningSuppression();
    IFC_RETURN(ButtonBase::OnPointerExited(args));
    return S_OK;
}

void Button::ClearFlyoutOpeningSuppression()
{
    if (auto button = static_cast<CButton*>(GetHandle()))
    {
        button->SetFlyoutOpeningSuppressed(false);
    }
}

// Open the associated Flyout next to the Button.
_Check_return_ HRESULT Button::OpenAssociatedFlyout()
{
    auto resetSuppressionOnExit = wil::scope_exit([this]()
    {
        ClearFlyoutOpeningSuppression();
    });

    const auto button = static_cast<CButton*>(GetHandle());
    if (!button || !button->IsFlyoutOpeningSuppressed())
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

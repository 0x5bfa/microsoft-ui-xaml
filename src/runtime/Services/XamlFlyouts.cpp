// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlFlyouts.h"
#include <FlyoutBase.g.h>
#include <FlyoutPresenter_Partial.h>
#include <MenuFlyout.g.h>
#include <MenuFlyoutPresenter.g.h>
#include <Popup.g.h>
#include <TextControlFlyoutHelper.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlFlyouts
{
    _Check_return_ HRESULT GetParentMenuFlyoutSubItem(_In_ CDependencyObject* nativeDO, _Outptr_ CDependencyObject** ppMenuFlyoutSubItem)
    {
        return DirectUI::MenuFlyoutPresenter::GetParentMenuFlyoutSubItem(nativeDO, ppMenuFlyoutSubItem);
    }

    _Check_return_ HRESULT Popup_OnClosed(_In_ CDependencyObject* nativePopup)
    {
        return DirectUI::Popup::OnClosed(nativePopup);
    }

    void Popup_OnIslandLostFocus(_In_ CDependencyObject* nativePopup)
    {
        DirectUI::Popup::OnIslandLostFocus(nativePopup);
    }

    _Check_return_ HRESULT FlyoutBase_ShowAt(_In_ CFlyoutBase* pFlyoutBase, _In_ CFrameworkElement* pTarget)
    {
        return DirectUI::FlyoutBase::ShowAtStatic(pFlyoutBase, pTarget);
    }

    _Check_return_ HRESULT FlyoutBase_ShowAt(_In_ CFlyoutBase* pFlyoutBase, _In_ CFrameworkElement* pTarget, _In_ wf::Point point, _In_ wf::Rect exclusionRect, _In_ xaml_primitives::FlyoutShowMode flyoutShowMode)
    {
        return DirectUI::FlyoutBase::ShowAtStatic(pFlyoutBase, pTarget, point, exclusionRect, flyoutShowMode);
    }

    _Check_return_ HRESULT MenuFlyout_ShowAt(_In_ CMenuFlyout* pMenuFlyout, _In_ CUIElement* pTarget, _In_ wf::Point point)
    {
        return DirectUI::MenuFlyout::ShowAtStatic(pMenuFlyout, pTarget, point);
    }

    _Check_return_ HRESULT FlyoutBase_CloseOpenFlyout(_In_opt_ CFlyoutBase* parentFlyout)
    {
        return DirectUI::FlyoutBase::CloseOpenFlyout(parentFlyout);
    }

    _Check_return_ HRESULT FlyoutBase_OnClosing(_In_ CFlyoutBase* object, _Out_ bool* cancel)
    {
        return DirectUI::FlyoutBase::OnClosingStatic(object, cancel);
    }

    _Check_return_ HRESULT FlyoutBase_GetPlacementTargetNoRef(_In_ CFlyoutBase* flyout, _Outptr_ CFrameworkElement** placementTarget)
    {
        return DirectUI::FlyoutBase::GetPlacementTargetNoRef(flyout, placementTarget);
    }

    _Check_return_ HRESULT TextControlFlyout_ShowAt(_In_ CFlyoutBase* flyoutBase, _In_ CFrameworkElement* target, wf::Point point, wf::Rect exclusionRect, xaml_primitives::FlyoutShowMode flyoutShowMode)
    {
        return DirectUI::TextControlFlyoutHelper::ShowAt(flyoutBase, target, point, exclusionRect, flyoutShowMode);
    }

    _Check_return_ HRESULT TextControlFlyout_AddProofingFlyout(_In_ CFlyoutBase* flyoutBase, _In_ CFrameworkElement* target)
    {
        return DirectUI::TextControlFlyoutHelper::AddProofingFlyout(flyoutBase, target);
    }

    _Check_return_ HRESULT TextControlFlyout_CloseIfOpen(_In_opt_ CFlyoutBase* flyoutBase)
    {
        return DirectUI::TextControlFlyoutHelper::CloseIfOpen(flyoutBase);
    }

    bool TextControlFlyout_IsGettingFocus(_In_opt_ CFlyoutBase* flyoutBase, _In_ CFrameworkElement* owner)
    {
        return DirectUI::TextControlFlyoutHelper::IsGettingFocus(flyoutBase, owner);
    }

    bool TextControlFlyout_IsElementChildOfOpenedFlyout(_In_opt_ CUIElement* element)
    {
        return DirectUI::TextControlFlyoutHelper::IsElementChildOfOpenedFlyout(element);
    }

    bool TextControlFlyout_IsElementChildOfTransientOpenedFlyout(_In_opt_ CUIElement* element)
    {
        return DirectUI::TextControlFlyoutHelper::IsElementChildOfTransientOpenedFlyout(element);
    }

    bool TextControlFlyout_IsElementChildOfProofingFlyout(_In_opt_ CUIElement* element)
    {
        return DirectUI::TextControlFlyoutHelper::IsElementChildOfProofingFlyout(element);
    }

    _Check_return_ HRESULT TextControlFlyout_DismissAllFlyoutsForOwner(_In_opt_ CUIElement* element)
    {
        return DirectUI::TextControlFlyoutHelper::DismissAllFlyoutsForOwner(element);
    }

    bool  TextControlFlyout_IsOpen(_In_ CFlyoutBase* flyoutBase)
    {
        return DirectUI::TextControlFlyoutHelper::IsOpen(flyoutBase);
    }

    _Check_return_ HRESULT GetTransientTarget(_In_ CDependencyObject* nativeControl, _Outptr_ CDependencyObject** nativeTarget)
    {
        return DirectUI::FlyoutPresenter::GetTargetIfOpenedAsTransientStatic(nativeControl, nativeTarget);
    }
}

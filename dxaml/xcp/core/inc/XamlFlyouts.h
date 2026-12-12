// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <NamespaceAliases.h>
#include <fwd/windows.foundation.h>
#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CFlyoutBase;
class CFrameworkElement;
class CMenuFlyout;
class CUIElement;
XAML_ABI_NAMESPACE_BEGIN
namespace Microsoft::UI::Xaml::Controls::Primitives { enum FlyoutShowMode : int; }
XAML_ABI_NAMESPACE_END

namespace XamlFlyouts
{
    _Check_return_ HRESULT GetParentMenuFlyoutSubItem(_In_ CDependencyObject* nativeDO, _Outptr_ CDependencyObject** ppMenuFlyoutSubItem);

    _Check_return_ HRESULT Popup_OnClosed(_In_ CDependencyObject* nativePopup);

    void Popup_OnIslandLostFocus(_In_ CDependencyObject* nativePopup);

    _Check_return_ HRESULT FlyoutBase_ShowAt(_In_ CFlyoutBase* pFlyoutBase, _In_ CFrameworkElement* pTarget);

    _Check_return_ HRESULT FlyoutBase_ShowAt(_In_ CFlyoutBase* pFlyoutBase, _In_ CFrameworkElement* pTarget, _In_ wf::Point point, _In_ wf::Rect exclusionRect, _In_ xaml_primitives::FlyoutShowMode flyoutShowMode);

    _Check_return_ HRESULT MenuFlyout_ShowAt(_In_ CMenuFlyout* pMenuFlyout, _In_ CUIElement* pTarget, _In_ wf::Point point);

    _Check_return_ HRESULT FlyoutBase_CloseOpenFlyout(_In_opt_ CFlyoutBase* parentFlyout);

    _Check_return_ HRESULT FlyoutBase_OnClosing(_In_ CFlyoutBase* object, _Out_ bool* cancel);

    _Check_return_ HRESULT FlyoutBase_GetPlacementTargetNoRef(_In_ CFlyoutBase* flyout, _Outptr_ CFrameworkElement** placementTarget);

    _Check_return_ HRESULT TextControlFlyout_ShowAt(_In_ CFlyoutBase* flyoutBase, _In_ CFrameworkElement* target, wf::Point point, wf::Rect exclusionRect, xaml_primitives::FlyoutShowMode flyoutShowMode);

    _Check_return_ HRESULT TextControlFlyout_AddProofingFlyout(_In_ CFlyoutBase* flyoutBase, _In_ CFrameworkElement* target);

    _Check_return_ HRESULT TextControlFlyout_CloseIfOpen(_In_opt_ CFlyoutBase* flyoutBase);

    bool TextControlFlyout_IsGettingFocus(_In_opt_ CFlyoutBase* flyoutBase, _In_ CFrameworkElement* owner);

    bool TextControlFlyout_IsElementChildOfOpenedFlyout(_In_opt_ CUIElement* element);

    bool TextControlFlyout_IsElementChildOfTransientOpenedFlyout(_In_opt_ CUIElement* element);

    bool TextControlFlyout_IsElementChildOfProofingFlyout(_In_opt_ CUIElement* element);

    _Check_return_ HRESULT TextControlFlyout_DismissAllFlyoutsForOwner(_In_opt_ CUIElement* element);

    bool TextControlFlyout_IsOpen(_In_ CFlyoutBase* flyoutBase);

    _Check_return_ HRESULT GetTransientTarget(_In_ CDependencyObject* nativeControl, _Outptr_ CDependencyObject** nativeTarget);
}

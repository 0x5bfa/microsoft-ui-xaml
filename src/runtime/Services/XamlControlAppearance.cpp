// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlControlAppearance.h"
#include <Control.g.h>
#include <VisualStateManager.g.h>
#include <FrameworkApplication_partial.h>
#include <DefaultStyles.h>
#include <Style.h>
#include <Style.g.h>
#include <VisualStateToken.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlControlAppearance
{
    _Check_return_ HRESULT Control_UpdateVisualState(_In_ CDependencyObject* nativeTarget, _In_ bool fUseTransitions)
    {
        return DirectUI::Control::UpdateVisualState(nativeTarget, fUseTransitions);
    }

    _Check_return_ HRESULT Control_UpdateEngagementState(_In_ CControl* nativeTarget, _In_ bool fEngage)
    {
        return DirectUI::Control::UpdateEngagementState(nativeTarget, fEngage);
    }

    _Check_return_ HRESULT Control_GetBuiltInStyle(
        _In_ CDependencyObject* nativeTarget,
        _Out_ CStyle** nativeStyle)
    {
        ctl::ComPtr<DependencyObject> dobj;
        ctl::ComPtr<Style> style;

        IFCPTR_RETURN(nativeStyle);
        *nativeStyle = nullptr;

        // Get the framework peer
        DXamlCore* pCore = DXamlCore::GetCurrent();
        if (SUCCEEDED(DirectUI::DependencyObject::GetRuntimeInterface(nativeTarget, &dobj)))
        {
            IFC_RETURN(pCore->GetDefaultStyles()->GetDefaultStyleByKey(dobj.Get(), &style));

            if (style)
            {
                *nativeStyle = static_cast<CStyle*>(style->GetHandle());
                AddRefInterface(*nativeStyle);
            }
        }

        return S_OK;
    }

    _Check_return_ HRESULT VisualStateManager_CustomVSMGoToState(_In_ CDependencyObject* pControl, _In_ VisualStateToken token, _In_ int groupIndex, _In_ bool useTransitions, _Out_ bool* bSucceeded)
    {
        return DirectUI::VisualStateManager::CustomVSMGoToState(pControl, token, groupIndex, useTransitions, bSucceeded);
    }

    DirectUI::FocusVisualKind GetFocusVisualKind()
    {
        return DirectUI::FrameworkApplication::GetFocusVisualKind();
    }

    Theming::Theme GetApplicationRequestedTheme()
    {
        return DirectUI::FrameworkApplication::GetApplicationRequestedTheme();
    }

    _Check_return_ HRESULT GetApplicationHighContrastAdjustment(_Out_ DirectUI::ApplicationHighContrastAdjustment* pApplicationHighContrastAdjustment)
    {
        return DirectUI::FrameworkApplication::GetApplicationHighContrastAdjustment(pApplicationHighContrastAdjustment);
    }

    _Check_return_ HRESULT LoadThemeResources()
    {
        DXamlCore* pCore = DXamlCore::GetCurrent();
        IFCCATASTROPHIC_RETURN(pCore);

        auto defaultStyles = pCore->GetDefaultStyles();
        if (defaultStyles) // This can be null during XamlCore shutdown
        {
            IFC_RETURN(defaultStyles->GetStyleCache()->LoadThemeResources());
        }

        return S_OK;
    }

    _Check_return_ HRESULT IsAnimationEnabled(
        _Out_ bool* pIsAnimationEnabled)
    {
        *pIsAnimationEnabled = false;
        bool result = false;

        IFC_RETURN(DXamlCore::GetCurrent()->IsAnimationEnabled(&result));

        *pIsAnimationEnabled = result;

        return S_OK;
    }
}

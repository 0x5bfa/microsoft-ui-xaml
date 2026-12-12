// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"

#include "framework.h"
#include "XamlCompositionBrush.h"
#include "focusmgr.h"
#include "DOCollection.h"

#include <XamlControlAppearance.h>
#include <XamlPropertyProjection.h>
#include <XamlTransitions.h>
#include <XamlWindowing.h>
#include "XamlParserCallbacks.h"

_Check_return_ HRESULT CDependencyObject::SetRuntimeExpectedReference()
{
    return E_NOTIMPL;
}

_Check_return_ HRESULT CDependencyObject::ClearRuntimeExpectedReference()
{
    return E_NOTIMPL;
}

_Check_return_ HRESULT DirectUI::XamlParserCallbacks::FrameworkCallbacks_CheckPeerType(_In_ CDependencyObject*, _In_ const xstring_ptr&, _In_ XINT32)
{
    return E_NOTIMPL;
}

_Check_return_ HRESULT XamlPropertyProjection::ExternalObjectReference_GetTarget(_In_ CDependencyObject*, _Outptr_opt_result_maybenull_ IInspectable**)
{
    return E_NOTIMPL;
}

bool XamlTransitions::ShouldPlayImplicitShowHideAnimation(_In_ CUIElement* nativeTarget)
{
    return false;
}

_Check_return_ HRESULT XamlControlAppearance::IsAnimationEnabled(_Out_ bool* pIsAnimationEnabled)
{
    return E_NOTIMPL;
}

_Check_return_ HRESULT XamlControlAppearance::LoadThemeResources()
{
    return E_NOTIMPL;
}

_Check_return_ HRESULT CXamlCompositionBrush::NotifyConnected()
{
    return E_NOTIMPL;
}

_Check_return_ HRESULT CXamlCompositionBrush::NotifyDisconnected()
{
    return E_NOTIMPL;
}

_Check_return_ HRESULT XamlPropertyProjection::GetCustomTypeFullName(
        _In_ CDependencyObject* ,
        _Out_ xstring_ptr* )
{
    return E_NOTIMPL;
}

_Check_return_ HRESULT CDependencyObjectCollection::NotifyCollectionChanged(_In_ DirectUI::CollectionChange, _In_ XUINT32)
{
    return S_OK;
}

_Check_return_ HRESULT CDependencyObject::RefreshExpressionsOnThemeChange(_In_ Theming::Theme theme, _In_ bool forceRefresh)
{
    return S_OK;
}

_Check_return_ HRESULT XamlWindowing::OnCompositionContentStateChangedForUWP()
{
    return E_NOTIMPL;
}

_Check_return_ HRESULT CXamlCompositionBrush::NotifyElementConnected(_In_ CDependencyObject* connectedElement)
{
    return E_NOTIMPL;
}

bool CXamlCompositionBrush::HasConnectionOverrides()
{
    return false;
}

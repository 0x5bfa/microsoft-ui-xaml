// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minxcptypes.h>
#include <namespacealiases.h>
#include <cstdint>

#include <sal.h>
#include <winerror.h>

class CCoreServices;
class CUIElement;
class CValue;
class CVisualStateGroup;
namespace DirectUI { enum class TransitionTrigger : uint8_t; }

namespace XamlLayout
{
    _Check_return_ HRESULT SetCurrentTransitionLocation(
        _In_ CUIElement* pTarget,
        _In_ XFLOAT left,
        _In_ XFLOAT top,
        _In_ XFLOAT width,
        _In_ XFLOAT height);

    _Check_return_ HRESULT SetElementEntering(
        _In_ CUIElement* pTarget,
        _In_ bool fValue);

    _Check_return_ HRESULT SetElementLeaving(
        _In_ CUIElement* pTarget,
        _In_ bool fValue);

    _Check_return_ HRESULT QueryElementTransition(
        _In_ CUIElement* pTarget,
        _Out_ bool* pHasTransition,
        _Out_opt_ DirectUI::TransitionTrigger* pTransitionTrigger);

    _Check_return_ HRESULT GetTransitionLayoutTick(
        _In_ CUIElement* pTarget,
        _Out_ XINT16* pTick);

    _Check_return_ HRESULT DeferContainerUnlink(
        _In_ CUIElement* pTarget);

    _Check_return_ HRESULT GetCurrentVisualState(
        _In_ CVisualStateGroup* pVisualStateGroup,
        _Out_ CValue* pCurrentState);

    _Check_return_ HRESULT CreateTransitionElement(
        _In_ CCoreServices* pCore,
        _In_ CUIElement* pTargetUIElement,
        _In_opt_ CUIElement* pParentElement,
        _In_ bool isAbsolutelyPositioned,
        _Outptr_ CUIElement** ppTransitionElement);

    _Check_return_ HRESULT DestroyTransitionElement(
        _In_ CCoreServices* pCore,
        _In_opt_ CUIElement* pTargetUIElement,
        _In_opt_ CUIElement* pParentElement,
        _In_opt_ CUIElement* pTransitionElement);

    _Check_return_ HRESULT SetTransitionDestinationOffset(
        _In_ CUIElement* pTransitionElement,
        _In_ XFLOAT x,
        _In_ XFLOAT y);
}

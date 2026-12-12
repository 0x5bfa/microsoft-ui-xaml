// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlFocusNavigation.h"
#include <UIElement.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlFocusNavigation
{
    _Check_return_ HRESULT ProcessTabStop(_In_ CContentRoot* contentRoot, _In_opt_ CDependencyObject* pFocusedElement, _In_opt_ CDependencyObject* pCandidateTabStopElement, const bool isShiftPressed, const bool didCycleFocusAtRootVisualScope, _Outptr_result_maybenull_ CDependencyObject** ppNewTabStop, _Out_ bool* pIsTabStopOverridden)
    {
        return DirectUI::UIElement::ProcessTabStop(contentRoot, pFocusedElement, pCandidateTabStopElement, isShiftPressed, didCycleFocusAtRootVisualScope, ppNewTabStop, pIsTabStopOverridden);
    }

    _Check_return_ HRESULT GetNextTabStop(_In_ CDependencyObject* pFocusedElement, _Outptr_result_maybenull_ CDependencyObject** ppNextTabStop)
    {
        return DirectUI::UIElement::GetNextTabStop(pFocusedElement, ppNextTabStop);
    }

    _Check_return_ HRESULT GetPreviousTabStop(_In_ CDependencyObject* pFocusedElement, _Outptr_result_maybenull_ CDependencyObject** ppPreviousTabStop)
    {
        return DirectUI::UIElement::GetPreviousTabStop(pFocusedElement, ppPreviousTabStop);
    }

    _Check_return_ HRESULT GetFirstFocusableElement(_In_ CDependencyObject* pSearchStart, _Outptr_result_maybenull_ CDependencyObject** ppFirstFocusable)
    {
        return DirectUI::UIElement::GetFirstFocusableElement(pSearchStart, ppFirstFocusable);
    }

    _Check_return_ HRESULT GetLastFocusableElement(_In_ CDependencyObject* pSearchStart, _Outptr_result_maybenull_ CDependencyObject** ppLastFocusable)
    {
        return DirectUI::UIElement::GetLastFocusableElement(pSearchStart, ppLastFocusable);
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <sal.h>
#include <winerror.h>

class CContentRoot;
class CDependencyObject;

namespace XamlFocusNavigation
{
    _Check_return_ HRESULT ProcessTabStop(_In_ CContentRoot* contentRoot, _In_opt_ CDependencyObject* pFocusedElement, _In_opt_ CDependencyObject* pCandidateTabStopElement, const bool isShiftPressed, const bool didCycleFocusAtRootVisualScope, _Outptr_result_maybenull_ CDependencyObject** ppNewTabStop, _Out_ bool* pIsTabStopOverridden);

    _Check_return_ HRESULT GetNextTabStop(_In_ CDependencyObject* pFocusedElement, _Outptr_result_maybenull_ CDependencyObject** ppNextTabStop);

    _Check_return_ HRESULT GetPreviousTabStop(_In_ CDependencyObject* pFocusedElement, _Outptr_result_maybenull_ CDependencyObject** ppPreviousTabStop);

    _Check_return_ HRESULT GetFirstFocusableElement(_In_ CDependencyObject* pSearchStart, _Outptr_result_maybenull_ CDependencyObject** ppFirstFocusable);

    _Check_return_ HRESULT GetLastFocusableElement(_In_ CDependencyObject* pSearchStart, _Outptr_result_maybenull_ CDependencyObject** ppLastFocusable);
}

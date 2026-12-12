// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <sal.h>
#include <winerror.h>

class CAutomationPeer;
class CDependencyObject;

namespace XamlAccessibility
{
    _Check_return_ HRESULT GetLogicalParentForAutomation(_In_ CDependencyObject* nativeTarget, _Outptr_ CDependencyObject** ppLogicalParentForAP);

    _Check_return_ HRESULT CreateTextElementAutomationPeer(_In_ CDependencyObject* nativeTarget, _Out_ CAutomationPeer** returnAP);
}

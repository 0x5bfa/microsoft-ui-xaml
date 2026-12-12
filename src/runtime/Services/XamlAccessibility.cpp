// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlAccessibility.h"
#include <FrameworkElement.g.h>
#include <AutomationPeer.g.h>
#include <TextElement.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlAccessibility
{
    _Check_return_ HRESULT GetLogicalParentForAutomation(_In_ CDependencyObject* nativeTarget, _Outptr_ CDependencyObject** ppLogicalParentForAP)
    {
        return DirectUI::FrameworkElement::GetLogicalParentForAPCore(nativeTarget, ppLogicalParentForAP);
    }

    _Check_return_ HRESULT CreateTextElementAutomationPeer(_In_ CDependencyObject* nativeTarget, _Out_ CAutomationPeer** returnAP)
    {
        return DirectUI::TextElement::OnCreateAutomationPeer(nativeTarget, returnAP);
    }
}

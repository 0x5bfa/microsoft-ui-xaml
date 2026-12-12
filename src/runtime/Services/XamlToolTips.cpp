// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlToolTips.h"
#include <ToolTipService.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlToolTips
{
    _Check_return_ HRESULT RegisterToolTip(_In_ CDependencyObject* owner, _In_ CFrameworkElement* container)
    {
        return ToolTipService::RegisterToolTipFromCore(owner, container);
    }

    _Check_return_ HRESULT UnregisterToolTip(_In_ CDependencyObject* owner, _In_ CFrameworkElement* container)
    {
        return ToolTipService::UnregisterToolTipFromCore(owner, container);
    }

    _Check_return_ HRESULT OnOwnerPointerEntered(_In_ CDependencyObject* sender, _In_ CPointerEventArgs* args)
    {
        return ToolTipService::OnOwnerPointerEnteredFromCore(sender, args);
    }

    _Check_return_ HRESULT OnOwnerPointerExitedOrLostOrCanceled(_In_ CDependencyObject* sender, _In_ CPointerEventArgs* args)
    {
        return ToolTipService::OnOwnerPointerExitedOrLostOrCanceledFromCore(sender, args);
    }

    _Check_return_ HRESULT OnOwnerGotFocus(_In_ CDependencyObject* sender, _In_ CRoutedEventArgs* args)
    {
        return ToolTipService::OnOwnerGotFocusFromCore(sender, args);
    }

    _Check_return_ HRESULT OnOwnerLostFocus(_In_ CDependencyObject* sender, _In_ CRoutedEventArgs* args)
    {
        return ToolTipService::OnOwnerLostFocusFromCore(sender, args);
    }
}

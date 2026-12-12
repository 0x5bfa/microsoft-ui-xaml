// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CFrameworkElement;
class CPointerEventArgs;
class CRoutedEventArgs;

namespace XamlToolTips
{
    _Check_return_ HRESULT RegisterToolTip(_In_ CDependencyObject* owner, _In_ CFrameworkElement* container);

    _Check_return_ HRESULT UnregisterToolTip(_In_ CDependencyObject* owner, _In_ CFrameworkElement* container);

    _Check_return_ HRESULT OnOwnerPointerEntered(_In_ CDependencyObject* sender, _In_ CPointerEventArgs* args);

    _Check_return_ HRESULT OnOwnerPointerExitedOrLostOrCanceled(_In_ CDependencyObject* sender, _In_ CPointerEventArgs* args);

    _Check_return_ HRESULT OnOwnerGotFocus(_In_ CDependencyObject* sender, _In_ CRoutedEventArgs* args);

    _Check_return_ HRESULT OnOwnerLostFocus(_In_ CDependencyObject* sender, _In_ CRoutedEventArgs* args);
}

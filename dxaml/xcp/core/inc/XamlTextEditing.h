// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minwindef.h>
#include <minxcptypes.h>
#include <internaleventhandler.h>
#include <sal.h>
#include <winerror.h>

class CDependencyObject;
struct IInspectable;

namespace XamlTextEditing
{
    _Check_return_ HRESULT AddProofingMenuItemHandler(_In_ CDependencyObject* pMenuFlyoutItem, _In_ INTERNAL_EVENT_HANDLER eventHandler);

    _Check_return_ HRESULT Hyperlink_OnClick(_In_ CDependencyObject* nativeHost);

    void PopCaretBrowsingDialog(_In_ IInspectable* xamlRoot);
}

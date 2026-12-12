// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CUIElement;

namespace XamlItemPresentation
{
    _Check_return_ HRESULT ExecuteDeferredUnlinkAction(_In_ CUIElement* nativeTarget);

    _Check_return_ HRESULT ValidateCommandBarElement(_In_ CDependencyObject* pObject);

    _Check_return_ HRESULT ValidateHubSection(_In_ CDependencyObject* pObject);

    _Check_return_ HRESULT ValidateMenuFlyoutItem(_In_ CDependencyObject* pObject);
}

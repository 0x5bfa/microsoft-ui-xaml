// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CDragEventArgs;
class CUIElement;
struct IInspectable;

namespace XamlDragDrop
{
    _Check_return_ HRESULT NotifyCanDragChanged(_In_ CUIElement* nativeTarget, _In_ bool fCanDrag);

    _Check_return_ HRESULT PopulateDragEventArgs(_In_ CDragEventArgs* pArgs);

    _Check_return_ HRESULT CheckIfCustomVisualShouldBeCleared(_In_ CDependencyObject* pSource);

    _Check_return_ HRESULT ResetAcceptedOperationOnLeave(_In_ IInspectable* pOperation, _In_ CDependencyObject* pSource);

    _Check_return_ HRESULT SetAcceptedOperationOwner(_In_ IInspectable* pOperation, _In_opt_ CDependencyObject* pSource);

    _Check_return_ HRESULT DragEventArgs_GetIsDeferred(_In_ CDragEventArgs* args, _Out_ bool* isDeferred);

    _Check_return_ HRESULT IsDraggableOrPannable(_In_ CUIElement* pUIElement, _Out_ bool* pIsDraggableOrPannable);

    bool IsOperationInProgress();
}

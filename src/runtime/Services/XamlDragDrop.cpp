// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlDragDrop.h"
#include <UIElement.g.h>
#include <DragDropInternal.h>
#include <DragEventArgs.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlDragDrop
{
    _Check_return_ HRESULT NotifyCanDragChanged(_In_ CUIElement* nativeTarget, _In_ bool fCanDrag)
    {
        return DirectUI::UIElement::NotifyCanDragChanged(nativeTarget, fCanDrag);
    }

    _Check_return_ HRESULT PopulateDragEventArgs(_In_ CDragEventArgs* pArgs)
    {
        return DirectUI::DragDrop::PopulateDragEventArgs(pArgs);
    }

    _Check_return_ HRESULT CheckIfCustomVisualShouldBeCleared(_In_ CDependencyObject* pSource)
    {
        return DirectUI::DragDrop::CheckIfCustomVisualShouldBeCleared(pSource);
    }

    _Check_return_ HRESULT ResetAcceptedOperationOnLeave(_In_ IInspectable* pOperation, _In_ CDependencyObject* pSource)
    {
        return DirectUI::RaiseDragDropEventAsyncOperation::CheckIfAcceptedOperationShouldBeCleared(pOperation, pSource);
    }

    _Check_return_ HRESULT SetAcceptedOperationOwner(_In_ IInspectable* pOperation, _In_opt_ CDependencyObject* pSource)
    {
        return DirectUI::RaiseDragDropEventAsyncOperation::SetAcceptedOperationSetterUIElement(pOperation, pSource);
    }

    _Check_return_ HRESULT DragEventArgs_GetIsDeferred(_In_ CDragEventArgs* args, _Out_ bool* isDeferred)
    {
        return DirectUI::DragEventArgs::GetIsDeferred(args, isDeferred);
    }

    _Check_return_ HRESULT IsDraggableOrPannable(_In_ CUIElement* pUIElement, _Out_ bool* pIsDraggableOrPannable)
    {
        return DirectUI::UIElement::IsDraggableOrPannable(pUIElement, pIsDraggableOrPannable);
    }

    bool IsOperationInProgress()
    {
        return DirectUI::DXamlCore::IsWinRTDndOperationInProgress();
    }
}

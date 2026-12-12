// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"

#include "xcpsafe.h"
#include "MetadataAPI.h"
#include "FocusProperties.h"
#include <FocusSelection.h>
#include "RootScale.h"
#include "XamlInputOperations.h"

using namespace DirectUI;

namespace XamlInput
{
_Check_return_ HRESULT GetKeyboardModifiers(_Out_ wsy::VirtualKeyModifiers* pnKeyboardModifiers)
{
    XUINT32 modifierKeys = 0;

    IFCEXPECT_RETURN(pnKeyboardModifiers);
    *pnKeyboardModifiers = wsy::VirtualKeyModifiers::VirtualKeyModifiers_None;

    // Get the Keyboard modifiers state from platform service.

    if (gps.IsValid( ))
    {
        IFC_RETURN(gps->GetKeyboardModifiersState(&modifierKeys));
    }

    // Convert the modifierKeys with WinRT VirtualKeyModifiers definition
    if (modifierKeys & KEY_MODIFIER_ALT)
    {
        *pnKeyboardModifiers |= wsy::VirtualKeyModifiers::VirtualKeyModifiers_Menu;
    }
    if (modifierKeys & KEY_MODIFIER_CTRL)
    {
        *pnKeyboardModifiers |= wsy::VirtualKeyModifiers::VirtualKeyModifiers_Control;
    }
    if (modifierKeys & KEY_MODIFIER_SHIFT)
    {
        *pnKeyboardModifiers |= wsy::VirtualKeyModifiers::VirtualKeyModifiers_Shift;
    }
    if (modifierKeys & KEY_MODIFIER_WINDOWS)
    {
        *pnKeyboardModifiers |= wsy::VirtualKeyModifiers::VirtualKeyModifiers_Windows;
    }

    return S_OK;
}

_Check_return_ HRESULT CanHaveFocusableChildren(
    _In_ CDependencyObject* pElement,
    _Out_ bool *pCanHaveFocusableChildren)
{
    bool canHaveFocusableChildren = false;
    *pCanHaveFocusableChildren = false;

    IFCPTR_RETURN(pElement);

    canHaveFocusableChildren = FocusProperties::CanHaveFocusableChildren(pElement);

    *pCanHaveFocusableChildren = canHaveFocusableChildren;

    return S_OK;
}

_Check_return_ HRESULT RaiseDragDropEvent(
    _In_ CContentRoot* contentRoot,
    _In_ CCoreServices* pCore,
    _In_ DirectUI::DragDropMessageType msgType,
    _In_ XPOINTF dropPoint,
    _In_ bool raiseDragEventsSync /*= false*/,
    _In_opt_ IInspectable* pWinRtDragInfo /*= nullptr*/,
    _In_opt_ IInspectable* pDragDropAsyncOperation /*= nullptr*/,
    _Inout_opt_ DirectUI::DataPackageOperation* pAcceptedOperation /*= nullptr*/,
    _In_opt_ CDependencyObject* hitTestRoot /*= nullptr*/)
{
    DragMsg dragMessage;
    bool handled = false;
    MessageMap message = XCP_NULL;
    // If the drag events are not raised by DirectUI::DragDrop, the drop point comes in as physical pixels, we need to transform
    // to logical pixels for the input message.
    const XFLOAT scale = pWinRtDragInfo ? 1.0f / RootScale::GetRasterizationScaleForContentRoot(contentRoot) : 1.0f;

    IFCPTR_RETURN(pCore);

    switch(msgType)
    {
        case DirectUI::DragDropMessageType::DragEnter:
        {
            message = XCP_DRAGENTER;
            break;
        }
        case DirectUI::DragDropMessageType::DragLeave:
        {
            message = XCP_DRAGLEAVE;
            break;
        }
        case DirectUI::DragDropMessageType::DragOver:
        {
            message = XCP_DRAGOVER;
            break;
        }
        case DirectUI::DragDropMessageType::Drop:
        {
            message = XCP_DROP;
            break;
        }
        default:
        {
            IFC_RETURN(E_UNEXPECTED);
        }
    }

    dragMessage.m_xPos = static_cast<XINT32>(dropPoint.x * scale);
    dragMessage.m_yPos = static_cast<XINT32>(dropPoint.y * scale);

    dragMessage.m_fileCount = 0;
    dragMessage.m_filePathSize = 0;
    dragMessage.m_filePaths = NULL;
    dragMessage.m_msgID = message;

    if (pWinRtDragInfo == nullptr)
    {
        // Legacy Drag and Drop

        // hitTestRoot only supported for WinRT Drag Drop path
        ASSERT(hitTestRoot == nullptr);
        IFC_RETURN(contentRoot->GetInputManager().GetDragDropProcessor().ProcessDragDrop(&dragMessage, false /*bRequireMouseMoveForDragOver*/, !!raiseDragEventsSync /*bRaiseDragEventsSync*/, &handled));
    }
    else
    {
        IFC_RETURN(contentRoot->GetInputManager().GetDragDropProcessor().ProcessWinRtDragDrop(&dragMessage, pWinRtDragInfo, pDragDropAsyncOperation, pAcceptedOperation, hitTestRoot));
    }

    return S_OK;
}
}

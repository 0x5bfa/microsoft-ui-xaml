// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minxcptypes.h>
#include <namespacealiases.h>
#include <cstdint>

#include <sal.h>
#include <winerror.h>

class CContentRoot;
class CCoreServices;
class CDependencyObject;
namespace ABI::Windows::System { enum VirtualKeyModifiers : unsigned int; }
namespace DirectUI { enum class DataPackageOperation : int; }
namespace DirectUI { enum class DragDropMessageType : uint8_t; }
struct IInspectable;

namespace XamlInput
{
    _Check_return_ HRESULT GetKeyboardModifiers(
        _Out_ wsy::VirtualKeyModifiers* pnKeyboardModifiers);

    _Check_return_ HRESULT CanHaveFocusableChildren(
        _In_ CDependencyObject* pElement,
        _Out_ bool *pCanHaveFocusableChildren);

    _Check_return_ HRESULT RaiseDragDropEvent(
        _In_ CContentRoot* contentRoot,
        _In_ CCoreServices* pCore,
        _In_ DirectUI::DragDropMessageType msgType,
        _In_ XPOINTF dropPoint,
        _In_ bool raiseDragEventsSync = false,
        _In_opt_ IInspectable* pWinRtDragInfo = nullptr,
        _In_opt_ IInspectable* pDragDropAsyncOperation = nullptr,
        _Inout_opt_ DirectUI::DataPackageOperation* pAcceptedOperation = nullptr,
        _In_opt_ CDependencyObject* hitTestRoot = nullptr);
}

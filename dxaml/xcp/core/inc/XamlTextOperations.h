// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minxcptypes.h>
#include <namespacealiases.h>
#include <cstdint>

#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CFrameworkElement;
class CInline;
class CRichTextBlock;
class CRichTextBlockOverflow;
class CTextBlock;
class CTextElement;
class CTextPointerWrapper;
class CValue;
class xstring_ptr;
namespace ABI::Windows::Foundation { struct Rect; }

namespace XamlTextNavigation
{
    _Check_return_ HRESULT GetBaselineOffset(
        _In_ CDependencyObject* pObject,
        _Out_ XFLOAT* pfBaselineOffset);

    _Check_return_ HRESULT GetElementEdge(
        _In_ CTextElement* pTextElement,
        _In_ XINT32 iEdgeIndex,
        _Out_ CValue* pTextPointer);

    _Check_return_ HRESULT GetPointerLogicalDirection(
        _In_ CTextPointerWrapper* pTextPointer,
        _Out_ CValue* pLogicalDirection);

    _Check_return_ HRESULT GetPointerOffset(
        _In_ CTextPointerWrapper* pTextPointer,
        _Out_ XINT32* piOffset);

    _Check_return_ HRESULT GetPointerParent(
        _In_ CTextPointerWrapper* pTextPointer,
        _Out_ CValue* pParent);

    _Check_return_ HRESULT GetPointerVisualParent(
        _In_ CTextPointerWrapper* pTextPointer,
        _Out_ CValue* pParent);

    _Check_return_ HRESULT GetPointerPositionAtOffset(
        _In_ CTextPointerWrapper* pTextPointer,
        _In_ XINT32 iOffset,
        _In_ XINT32 iLogicalDirection,
        _Out_ CValue* pOffsetTextPointer);

    _Check_return_ HRESULT GetPointerCharacterRect(
        _In_ CTextPointerWrapper* pTextPointer,
        _In_ XINT32 iLogicalDirection,
        _Out_ wf::Rect* pRect);

    _Check_return_ HRESULT GetTextBlockEdge(
        _In_ CTextBlock* pTextBlock,
        _In_ XINT32 iEdgeIndex,
        _Out_ CValue* pTextPointer);

    _Check_return_ HRESULT GetTextBlockSelectionEdge(
        _In_ CTextBlock* pTextBlock,
        _In_ XINT32 iEdgeIndex,
        _Out_ CValue* pTextPointer);

    _Check_return_ HRESULT SelectTextBlockRange(
        _In_ CTextBlock* pTextBlock,
        _In_ CValue* pAnchorPositionTextPointer,
        _In_ CValue* pMovingPositionTextPointer);

    _Check_return_ HRESULT GetRichTextBlockPlainText(
        _In_ CFrameworkElement* pElement,
        _Out_ xstring_ptr* pstrPlainText);

    _Check_return_ HRESULT GetRichTextBlockEdge(
        _In_ CFrameworkElement* pElement,
        _In_ XINT32 iEdgeIndex,
        _Out_ CValue* pTextPointer);

    _Check_return_ HRESULT GetRichTextBlockSelectionEdge(
        _In_ CRichTextBlock* pRichTextBlock,
        _In_ XINT32 iEdgeIndex,
        _Out_ CValue* pTextPointer);

    _Check_return_ HRESULT SelectRichTextBlockRange(
        _In_ CRichTextBlock* pRichTextBlock,
        _In_ CValue* pAnchorPositionTextPointer,
        _In_ CValue* pMovingPositionTextPointer);

    _Check_return_ HRESULT GetTextPositionFromPoint(
        _In_ CFrameworkElement* pElement,
        _In_ XPOINTF point,
        _Out_ CValue* pTextPointer);

    _Check_return_ HRESULT GetOverflowMaster(
        _In_ CRichTextBlockOverflow* pObject,
        _Inout_ CRichTextBlock** ppMaster);

    _Check_return_ HRESULT GetLinkHostFrameworkElement(
        _In_ CInline* pLink,
        _Out_ CValue* pHostElement);
}

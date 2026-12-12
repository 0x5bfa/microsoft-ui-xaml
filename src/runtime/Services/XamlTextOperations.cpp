// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"

#include "xcpsafe.h"
#include "MetadataAPI.h"
#include "XamlTextOperations.h"

using namespace DirectUI;

namespace XamlTextNavigation
{
_Check_return_ HRESULT GetBaselineOffset(
    _In_ CDependencyObject* pObject,
    _Out_ XFLOAT *pfBaselineOffset)
{
    if (!pObject)
    {
        IFC_RETURN(E_UNEXPECTED);
    }

    if (auto pTextBoxBase = do_pointer_cast<CTextBoxBase>(pObject))
    {
        IFC_RETURN(pTextBoxBase->GetBaselineOffset(pfBaselineOffset));
    }
    else if (auto pTextBlock = do_pointer_cast<CTextBlock>(pObject))
    {
        IFC_RETURN(pTextBlock->GetBaselineOffset(pfBaselineOffset));
    }
    else if (auto pRichTextBlock = do_pointer_cast<CRichTextBlock>(pObject))
    {
        IFC_RETURN(pRichTextBlock->GetBaselineOffset(pfBaselineOffset));
    }
    else if (auto pRichTextBlockOverflow = do_pointer_cast<CRichTextBlockOverflow>(pObject))
    {
        IFC_RETURN(pRichTextBlockOverflow->GetBaselineOffset(pfBaselineOffset));
    }
    else
    {
        IFC_RETURN(E_UNEXPECTED);
    }

    return S_OK;
}

_Check_return_ HRESULT GetElementEdge(
    _In_ CTextElement* pTextElement,
    _In_ XINT32 iEdgeIndex,
    _Out_ CValue* pTextPointer)
{

    IFCEXPECT_RETURN(pTextElement);

    xref_ptr<CTextPointerWrapper> pTextPointerWrapper;
    switch(iEdgeIndex)
    {
        case CTextPointerWrapper::ElementEdge::ElementStart:
            IFC_RETURN(pTextElement->GetElementStart(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            break;

        case CTextPointerWrapper::ElementEdge::ContentStart:
            IFC_RETURN(pTextElement->GetContentStart(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            break;

        case CTextPointerWrapper::ElementEdge::ContentEnd:
            IFC_RETURN(pTextElement->GetContentEnd(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            break;

        case CTextPointerWrapper::ElementEdge::ElementEnd:
            IFC_RETURN(pTextElement->GetElementEnd(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            break;
    }

    if (pTextPointerWrapper != NULL)
    {
        pTextPointer->SetObjectNoRef(pTextPointerWrapper.detach());
    }
    else
    {
        pTextPointer->SetNull();
    }

    return S_OK;
}

_Check_return_ HRESULT GetPointerLogicalDirection(
    _In_ CTextPointerWrapper* pTextPointer,
    _Out_ CValue* pLogicalDirection)
{
    XUINT32 logicalDirectionValue = 0;

    IFCEXPECT_RETURN(pTextPointer);

    IFC_RETURN(pTextPointer->GetLogicalDirection(&logicalDirectionValue));
    pLogicalDirection->SetEnum(logicalDirectionValue);

    return S_OK;
}

_Check_return_ HRESULT GetPointerOffset(
    _In_ CTextPointerWrapper* pTextPointer,
    _Out_ XINT32* piOffset)
{
    IFCEXPECT_ASSERT_RETURN(pTextPointer);
    IFC_RETURN(pTextPointer->GetOffset(piOffset));

    return S_OK;
}

_Check_return_ HRESULT GetPointerParent(
    _In_ CTextPointerWrapper* pTextPointer,
    _Out_ CValue* pParent)
{
    CDependencyObject   *pParentElement      = NULL;

    IFCEXPECT_ASSERT_RETURN(pTextPointer);

    // pParentElement wasn't AddRef'ed.
    IFC_RETURN(pTextPointer->GetParent(&pParentElement));
    pParent->SetObjectAddRef(pParentElement);

    return S_OK;
}

_Check_return_ HRESULT GetPointerVisualParent(
    _In_ CTextPointerWrapper* pTextPointer,
    _Out_ CValue* pParent)
{
    CFrameworkElement *pParentElement = NULL;

    IFCEXPECT_ASSERT_RETURN(pTextPointer);

    // pParentElement wasn't AddRef'ed.
    IFC_RETURN(pTextPointer->GetVisualParent(&pParentElement));
    pParent->SetObjectAddRef(pParentElement);

    return S_OK;
}

_Check_return_ HRESULT GetPointerPositionAtOffset(
    _In_ CTextPointerWrapper* pTextPointer,
    _In_ XINT32 iOffset,
    _In_ XINT32 iLogicalDirection,
    _Out_ CValue* pOffsetTextPointer)
{

    IFCEXPECT_ASSERT_RETURN(pTextPointer != NULL);

    xref_ptr<CTextPointerWrapper> pTextPointerAtOffset;
    IFC_RETURN(pTextPointer->GetPositionAtOffset(
        iOffset,
        static_cast<RichTextServices::LogicalDirection::Enum>(iLogicalDirection),
        pTextPointerAtOffset.ReleaseAndGetAddressOf()));

    if (pTextPointerAtOffset != NULL)
    {
        pOffsetTextPointer->SetObjectAddRef(pTextPointerAtOffset);
    }
    else
    {
        pOffsetTextPointer->SetNull();
    }

    return S_OK;
}

_Check_return_ HRESULT GetPointerCharacterRect(
    _In_ CTextPointerWrapper* pTextPointer,
    _In_ XINT32 iLogicalDirection,
    _Out_ wf::Rect* pRect)
{
    XRECTF rect;

    IFCEXPECT_ASSERT_RETURN(pTextPointer != NULL);

    IFC_RETURN(pTextPointer->GetCharacterRect(
        static_cast<RichTextServices::LogicalDirection::Enum>(iLogicalDirection),
        &rect));

    pRect->X = rect.X;
    pRect->Y = rect.Y;
    pRect->Width = rect.Width;
    pRect->Height = rect.Height;

    return S_OK;
}

_Check_return_ HRESULT GetTextBlockEdge(
    _In_ CTextBlock* pTextBlock,
    _In_ XINT32 iEdgeIndex,
    _Out_ CValue* pTextPointer)
{

    IFCEXPECT_ASSERT_RETURN(pTextBlock);

    xref_ptr<CTextPointerWrapper> pTextPointerWrapper;
    switch(iEdgeIndex)
    {
        case CTextPointerWrapper::ElementEdge::ContentStart:
            IFC_RETURN(pTextBlock->GetContentStart(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            break;

        case CTextPointerWrapper::ElementEdge::ContentEnd:
            IFC_RETURN(pTextBlock->GetContentEnd(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            break;
    }

    if (pTextPointerWrapper != NULL)
    {
        pTextPointer->SetObjectAddRef(pTextPointerWrapper);
    }
    else
    {
        pTextPointer->SetNull();
    }

    return S_OK;
}

_Check_return_ HRESULT GetTextBlockSelectionEdge(
    _In_ CTextBlock* pTextBlock,
    _In_ XINT32 iEdgeIndex,
    _Out_ CValue* pTextPointer)
{

    IFCEXPECT_ASSERT_RETURN(pTextBlock);

    xref_ptr<CTextPointerWrapper> pTextPointerWrapper;
    switch(iEdgeIndex)
    {
        case CTextPointerWrapper::ElementEdge::ContentStart:
            IFC_RETURN(pTextBlock->GetSelectionStart(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            break;

        case CTextPointerWrapper::ElementEdge::ContentEnd:
            IFC_RETURN(pTextBlock->GetSelectionEnd(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            break;
    }

    if (pTextPointerWrapper != NULL)
    {
        pTextPointer->SetObjectAddRef(pTextPointerWrapper);
    }
    else
    {
        pTextPointer->SetNull();
    }

    return S_OK;
}

_Check_return_ HRESULT SelectTextBlockRange(
    _In_ CTextBlock* pTextBlock,
    _In_ CValue* pAnchorPositionTextPointer,
    _In_ CValue* pMovingPositionTextPointer)
{
    CTextPointerWrapper *pAnchorPositionWrapper = NULL;
    CTextPointerWrapper *pMovingPositionWrapper = NULL;

    if (!pTextBlock ||
        !pAnchorPositionTextPointer ||
        !pAnchorPositionTextPointer->AsObject() ||
        !pAnchorPositionTextPointer->AsObject()->OfTypeByIndex<KnownTypeIndex::TextPointerWrapper>() ||
        !pMovingPositionTextPointer ||
        !pMovingPositionTextPointer->AsObject() ||
        !pMovingPositionTextPointer->AsObject()->OfTypeByIndex<KnownTypeIndex::TextPointerWrapper>())
    {
        IFC_RETURN(E_UNEXPECTED);
    }

    pAnchorPositionWrapper = do_pointer_cast<CTextPointerWrapper>(pAnchorPositionTextPointer->AsObject());
    pMovingPositionWrapper = do_pointer_cast<CTextPointerWrapper>(pMovingPositionTextPointer->AsObject());

    IFC_RETURN(pTextBlock->Select(pAnchorPositionWrapper, pMovingPositionWrapper));

    return S_OK;
}

_Check_return_ HRESULT GetRichTextBlockPlainText(
    _In_ CFrameworkElement* pElement,
    _Out_ xstring_ptr* pstrPlainText)
{
    IFC_RETURN(CRichTextBlock::GetPlainText(
            pElement,
            pstrPlainText));

    return S_OK;
}

_Check_return_ HRESULT SelectRichTextBlockRange(
    _In_ CRichTextBlock* pRichTextBlock,
    _In_ CValue* pAnchorPositionTextPointer,
    _In_ CValue* pMovingPositionTextPointer)
{
    CTextPointerWrapper *pAnchorPositionWrapper = NULL;
    CTextPointerWrapper *pMovingPositionWrapper = NULL;

    if (!pRichTextBlock ||
        !pRichTextBlock->OfTypeByIndex<KnownTypeIndex::RichTextBlock>() ||
        !pAnchorPositionTextPointer ||
        !pAnchorPositionTextPointer->AsObject() ||
        !pAnchorPositionTextPointer->AsObject()->OfTypeByIndex<KnownTypeIndex::TextPointerWrapper>() ||
        !pMovingPositionTextPointer ||
        !pMovingPositionTextPointer->AsObject() ||
        !pMovingPositionTextPointer->AsObject()->OfTypeByIndex<KnownTypeIndex::TextPointerWrapper>())
    {
        IFC_RETURN(E_UNEXPECTED);
    }

    pAnchorPositionWrapper = do_pointer_cast<CTextPointerWrapper>(pAnchorPositionTextPointer->AsObject());
    pMovingPositionWrapper = do_pointer_cast<CTextPointerWrapper>(pMovingPositionTextPointer->AsObject());

    IFC_RETURN(pRichTextBlock->Select(pAnchorPositionWrapper, pMovingPositionWrapper));

    return S_OK;
}

_Check_return_ HRESULT GetRichTextBlockEdge(
    _In_ CFrameworkElement* pElement,
    _In_ XINT32 iEdgeIndex,
    _Out_ CValue* pTextPointer)
{
    CRichTextBlock *pRichTextBlock = NULL;
    CRichTextBlockOverflow *pRichTextBlockOverflow = NULL;

    pRichTextBlock = do_pointer_cast<CRichTextBlock>(pElement);
    pRichTextBlockOverflow = do_pointer_cast<CRichTextBlockOverflow>(pElement);

    xref_ptr<CTextPointerWrapper> pTextPointerWrapper;
    switch(iEdgeIndex)
    {
        case CTextPointerWrapper::ElementEdge::ContentStart:
            if (pRichTextBlock != NULL)
            {
                IFC_RETURN(pRichTextBlock->GetContentStart(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            }
            else if (pRichTextBlockOverflow != NULL)
            {
                IFC_RETURN(pRichTextBlockOverflow->GetContentStart(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            }
            else
            {
                IFC_RETURN(E_UNEXPECTED);
            }
            break;

        case CTextPointerWrapper::ElementEdge::ContentEnd:
            if (pRichTextBlock != NULL)
            {
                IFC_RETURN(pRichTextBlock->GetContentEnd(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            }
            else if (pRichTextBlockOverflow != NULL)
            {
                IFC_RETURN(pRichTextBlockOverflow->GetContentEnd(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            }
            else
            {
                IFC_RETURN(E_UNEXPECTED);
            }
            break;
    }

    if (pTextPointerWrapper != NULL)
    {
        pTextPointer->SetObjectAddRef(pTextPointerWrapper);
    }
    else
    {
        pTextPointer->SetNull();
    }

    return S_OK;
}

_Check_return_ HRESULT GetRichTextBlockSelectionEdge(
    _In_ CRichTextBlock* pRichTextBlock,
    _In_ XINT32 iEdgeIndex,
    _Out_ CValue* pTextPointer)
{

    IFCEXPECT_ASSERT_RETURN(pRichTextBlock);

    xref_ptr<CTextPointerWrapper> pTextPointerWrapper;
    switch(iEdgeIndex)
    {
        case CTextPointerWrapper::ElementEdge::ContentStart:
            IFC_RETURN(pRichTextBlock->GetSelectionStart(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            break;

        case CTextPointerWrapper::ElementEdge::ContentEnd:
            IFC_RETURN(pRichTextBlock->GetSelectionEnd(pTextPointerWrapper.ReleaseAndGetAddressOf()));
            break;
    }

    if (pTextPointerWrapper != NULL)
    {
        pTextPointer->SetObjectAddRef(pTextPointerWrapper);
    }
    else
    {
        pTextPointer->SetNull();
    }

    return S_OK;
}

_Check_return_ HRESULT GetTextPositionFromPoint(
    _In_ CFrameworkElement* pElement,
    _In_ XPOINTF point,
    _Out_ CValue *pTextPointer)
{
    CRichTextBlock *pRichTextBlock = NULL;
    CRichTextBlockOverflow *pRichTextBlockOverflow = NULL;

    IFCEXPECT_ASSERT_RETURN(pElement);

    pRichTextBlock = do_pointer_cast<CRichTextBlock>(pElement);
    pRichTextBlockOverflow = do_pointer_cast<CRichTextBlockOverflow>(pElement);

    xref_ptr<CTextPointerWrapper> pTextPointerWrapper;
    if (pRichTextBlock != NULL)
    {
        IFC_RETURN(pRichTextBlock->GetTextPositionFromPoint(point, pTextPointerWrapper.ReleaseAndGetAddressOf()));
    }
    else if (pRichTextBlockOverflow != NULL)
    {
        IFC_RETURN(pRichTextBlockOverflow->GetTextPositionFromPoint(point, pTextPointerWrapper.ReleaseAndGetAddressOf()));
    }
    else
    {
        IFC_RETURN(E_UNEXPECTED);
    }

    if (pTextPointerWrapper != NULL)
    {
        pTextPointer->SetObjectAddRef(pTextPointerWrapper);
    }
    else
    {
        pTextPointer->SetNull();
    }

    return S_OK;
}

_Check_return_ HRESULT GetOverflowMaster(
    _In_ CRichTextBlockOverflow* pObject,
    _Inout_ CRichTextBlock** ppMaster
    )
{
    IFCPTR_RETURN(pObject);
    *ppMaster = pObject->m_pMaster;

    return S_OK;
}

_Check_return_ HRESULT GetLinkHostFrameworkElement(
    _In_ CInline* pLink,
    _Out_ CValue* pHostElement)
{
    CFrameworkElement *pHostFrameworkElement = nullptr;

    IFCEXPECT_RETURN(pLink);

    pHostFrameworkElement = pLink->GetContainingFrameworkElement();

    // If it's not NULL, return the object to the caller
    // with a ref count and with a type ID.
    if (pHostFrameworkElement != nullptr)
    {
        pHostElement->SetObjectAddRef(pHostFrameworkElement);
    }
    else
    {
        pHostElement->SetNull();
    }

    return S_OK;
}
}

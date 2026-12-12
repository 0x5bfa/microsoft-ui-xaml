// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlTextEditing.h"
#include <TextBox.g.h>
#include <PasswordBox.g.h>
#include <RichEditBox.g.h>
#include <TextBlock.g.h>
#include <RichTextBlock.g.h>
#include <Hyperlink.g.h>
#include <MenuFlyoutItem.g.h>
#include <CaretBrowsingDialog.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlTextEditing
{
    _Check_return_ HRESULT TextBox_OnApplyTemplateHandler(_In_ CDependencyObject* nativeTextBox)
    {
        return DirectUI::TextBox::OnApplyTemplateHandler(nativeTextBox);
    }

    _Check_return_ HRESULT TextBox_ShowPlaceholderTextHandler(_In_ CDependencyObject* nativeTextBox, _In_ bool isEnabled)
    {
        return DirectUI::TextBox::ShowPlaceholderTextHandler(nativeTextBox, isEnabled);
    }

    _Check_return_ HRESULT TextBox_OnTextChangingHandler(_In_ CTextBox* const nativeTextBox, _In_ bool fTextChanged)
    {
        return DirectUI::TextBox::OnTextChangingHandler(nativeTextBox, fTextChanged);
    }

    _Check_return_ HRESULT AddProofingMenuItemHandler(_In_ CDependencyObject* pMenuFlyoutItem, _In_ INTERNAL_EVENT_HANDLER eventHandler)
    {
        return DirectUI::MenuFlyoutItem::AddProofingItemHandlerStatic(pMenuFlyoutItem, eventHandler);
    }

    _Check_return_ HRESULT RichEditBox_HandleHyperlinkNavigation(_In_reads_( cLinkText) WCHAR* pLinkText, XUINT32 cLinkText)
    {
        return DirectUI::RichEditBox::HandleHyperlinkNavigation(pLinkText, cLinkText);
    }

    _Check_return_ HRESULT TextBox_OnContextMenuOpeningHandler(_In_ CDependencyObject* nativeTextBox, _In_ XFLOAT cursorLeft, _In_ XFLOAT cursorTop,  _Out_ bool& handled)
    {
        return DirectUI::TextBox::OnContextMenuOpeningHandler(nativeTextBox, cursorLeft, cursorTop, handled);
    }

    _Check_return_ HRESULT PasswordBox_OnApplyTemplateHandler(_In_ CPasswordBox* nativePasswordBox)
    {
        return DirectUI::PasswordBox::OnApplyTemplateHandler(nativePasswordBox);
    }

    _Check_return_ HRESULT PasswordBox_ShowPlaceholderTextHandler(_In_ CDependencyObject* nativePasswordBox, _In_ bool isEnabled)
    {
        return DirectUI::PasswordBox::ShowPlaceholderTextHandler(nativePasswordBox, isEnabled);
    }

    _Check_return_ HRESULT PasswordBox_OnContextMenuOpeningHandler(_In_ CDependencyObject* nativePasswordBox, _In_ XFLOAT cursorLeft, _In_ XFLOAT cursorTop, _Out_ bool& handled)
    {
        return DirectUI::PasswordBox::OnContextMenuOpeningHandler(nativePasswordBox, cursorLeft, cursorTop, handled);
    }

    _Check_return_ HRESULT RichEditBox_OnApplyTemplateHandler(_In_ CDependencyObject* nativeRichEditBox)
    {
        return DirectUI::RichEditBox::OnApplyTemplateHandler(nativeRichEditBox);
    }

    _Check_return_ HRESULT RichEditBox_OnTextChangingHandler(_In_ CDependencyObject* nativeRichEditBox, _In_ bool fTextChanged)
    {
        return DirectUI::RichEditBox::OnTextChangingHandler(nativeRichEditBox, fTextChanged);
    }

    _Check_return_ HRESULT RichEditBox_ShowPlaceholderTextHandler(_In_ CDependencyObject* nativeRichEditBox, _In_ bool isEnabled)
    {
        return DirectUI::RichEditBox::ShowPlaceholderTextHandler(nativeRichEditBox, isEnabled);
    }

    _Check_return_ HRESULT RichEditBox_OnContextMenuOpeningHandler(_In_ CDependencyObject* nativeRichEditBox, _In_ XFLOAT cursorLeft, _In_ XFLOAT cursorTop, _Out_ bool& handled)
    {
        return DirectUI::RichEditBox::OnContextMenuOpeningHandler(nativeRichEditBox, cursorLeft, cursorTop, handled);
    }

    _Check_return_ HRESULT TextBlock_OnContextMenuOpeningHandler(_In_ CDependencyObject* nativeTextBlock, _In_ XFLOAT cursorLeft, _In_ XFLOAT cursorTop, _Out_ bool& handled)
    {
        return DirectUI::TextBlock::OnContextMenuOpeningHandler(nativeTextBlock, cursorLeft, cursorTop, handled);
    }

    _Check_return_ HRESULT RichTextBlock_OnContextMenuOpeningHandler(_In_ CDependencyObject* nativeRichTextBlock, _In_ XFLOAT cursorLeft, _In_ XFLOAT cursorTop, _Out_ bool& handled)
    {
        return DirectUI::RichTextBlock::OnContextMenuOpeningHandler(nativeRichTextBlock, cursorLeft, cursorTop, handled);
    }

    bool HasDataboundText(_In_ CTextBlock* nativeTextBlock)
    {
        return DirectUI::TextBlock::HasDataboundText(nativeTextBlock);
    }

    _Check_return_ HRESULT Hyperlink_OnClick(
        _In_ CDependencyObject* nativeHost
        )
    {
        HRESULT hr = S_OK;
        DependencyObject *pDO = nullptr;
        IHyperlink *pHyperlink = nullptr;
        Hyperlink *pHyperlinkPrivate = nullptr;

        IFC(DirectUI::DependencyObject::GetRuntimeInterface(nativeHost, &pDO));
        IFC(ctl::do_query_interface(pHyperlink, pDO));
        pHyperlinkPrivate = static_cast<Hyperlink*>(pHyperlink);

        IFC(pHyperlinkPrivate->OnClick());

    Cleanup:
        ReleaseInterface(pHyperlink);
        ctl::release_interface(pDO);
        return hr;
    }

    _Check_return_ HRESULT PasswordBox_OnPasswordChangingHandler(_In_ CPasswordBox* const passwordBox, _In_ bool passwordChanged)
    {
        return DirectUI::PasswordBox::OnPasswordChangingHandler(passwordBox, passwordChanged);
    }

    _Check_return_ HRESULT TextBox_OnBeforeTextChangingHandler(_In_ CTextBox* const nativeTextBox, _In_ xstring_ptr* newString, _Out_ BOOLEAN* wasCanceled)
    {
        return DirectUI::TextBox::OnBeforeTextChangingHandler(nativeTextBox, newString, wasCanceled);
    }

    _Check_return_ HRESULT TextBox_OnSelectionChangingHandler(
        _In_ CDependencyObject* const nativeTextBox,
        _In_ long selectionStart,
        _In_ long selectionLength,
        _Out_ BOOLEAN* wasCanceled)
    {
        return DirectUI::TextBox::OnSelectionChangingHandler(nativeTextBox, selectionStart, selectionLength, wasCanceled);
    }

    _Check_return_ HRESULT RichEditBox_OnSelectionChangingHandler(
        _In_ CDependencyObject* const nativeRichEditBox,
        _In_ long selectionStart,
        _In_ long selectionLength,
        _Out_ BOOLEAN* wasCanceled)
    {
        return DirectUI::RichEditBox::OnSelectionChangingHandler(nativeRichEditBox, selectionStart, selectionLength, wasCanceled);
    }

    void PopCaretBrowsingDialog(_In_ IInspectable* xamlRoot)
    {
        DirectUI::PopCaretBrowsingContentDialog(xamlRoot);
    }

    _Check_return_ HRESULT TextBox_QueueUpdateSelectionFlyoutVisibility(_In_ CDependencyObject* nativeControl)
    {
        return DirectUI::TextBox::QueueUpdateSelectionFlyoutVisibility(nativeControl);
    }

    _Check_return_ HRESULT TextBlock_QueueUpdateSelectionFlyoutVisibility(_In_ CDependencyObject* nativeControl)
    {
        return DirectUI::TextBlock::QueueUpdateSelectionFlyoutVisibility(nativeControl);
    }

    _Check_return_ HRESULT RichEditBox_QueueUpdateSelectionFlyoutVisibility(_In_ CDependencyObject* nativeControl)
    {
        return DirectUI::RichEditBox::QueueUpdateSelectionFlyoutVisibility(nativeControl);
    }

    _Check_return_ HRESULT RichTextBlock_QueueUpdateSelectionFlyoutVisibility(_In_ CDependencyObject* nativeControl)
    {
        return DirectUI::RichTextBlock::QueueUpdateSelectionFlyoutVisibility(nativeControl);
    }

    _Check_return_ HRESULT PasswordBox_QueueUpdateSelectionFlyoutVisibility(_In_ CDependencyObject* nativeControl)
    {
        return DirectUI::PasswordBox::QueueUpdateSelectionFlyoutVisibility(nativeControl);
    }
}

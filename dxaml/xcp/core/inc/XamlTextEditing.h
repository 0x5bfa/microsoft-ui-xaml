// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minwindef.h>
#include <minxcptypes.h>
#include <internaleventhandler.h>
#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CPasswordBox;
class CTextBlock;
class CTextBox;
class xstring_ptr;
struct IInspectable;

namespace XamlTextEditing
{
    _Check_return_ HRESULT TextBox_OnApplyTemplateHandler(_In_ CDependencyObject* nativeTextBox);

    _Check_return_ HRESULT TextBox_ShowPlaceholderTextHandler(_In_ CDependencyObject* nativeTextBox, _In_ bool isEnabled);

    _Check_return_ HRESULT TextBox_OnTextChangingHandler(_In_ CTextBox* const nativeTextBox, _In_ bool fTextChanged);

    _Check_return_ HRESULT AddProofingMenuItemHandler(_In_ CDependencyObject* pMenuFlyoutItem, _In_ INTERNAL_EVENT_HANDLER eventHandler);

    _Check_return_ HRESULT TextBox_OnContextMenuOpeningHandler(_In_ CDependencyObject* nativeTextBox, _In_ XFLOAT cursorLeft, _In_ XFLOAT cursorTop, _Out_ bool& handled);

    _Check_return_ HRESULT PasswordBox_OnApplyTemplateHandler(_In_ CPasswordBox* nativePasswordBox);

    _Check_return_ HRESULT PasswordBox_ShowPlaceholderTextHandler(_In_ CDependencyObject* nativePasswordBox, _In_ bool isEnabled);

    _Check_return_ HRESULT PasswordBox_OnContextMenuOpeningHandler(_In_ CDependencyObject* nativePasswordBox, _In_ XFLOAT cursorLeft, _In_ XFLOAT cursorTop, _Out_ bool& handled);

    _Check_return_ HRESULT RichEditBox_OnApplyTemplateHandler(_In_ CDependencyObject* nativeRichEditBox);

    _Check_return_ HRESULT RichEditBox_OnTextChangingHandler(_In_ CDependencyObject* nativeRichEditBox, _In_ bool fTextChanged);

    _Check_return_ HRESULT RichEditBox_ShowPlaceholderTextHandler(_In_ CDependencyObject* nativeRichEditBox, _In_ bool isEnabled);

    _Check_return_ HRESULT RichEditBox_HandleHyperlinkNavigation(_In_reads_(cLinkText) WCHAR* pLinkText, XUINT32 cLinkText);

    _Check_return_ HRESULT RichEditBox_OnContextMenuOpeningHandler(_In_ CDependencyObject* nativeRichEditBox, _In_ XFLOAT cursorLeft, _In_ XFLOAT cursorTop, _Out_ bool& handled);

    _Check_return_ HRESULT TextBlock_OnContextMenuOpeningHandler(_In_ CDependencyObject* nativeTextBlock, _In_ XFLOAT cursorLeft, _In_ XFLOAT cursorTop, _Out_ bool& handled);

    _Check_return_ HRESULT RichTextBlock_OnContextMenuOpeningHandler(_In_ CDependencyObject* nativeRichTextBlock, _In_ XFLOAT cursorLeft, _In_ XFLOAT cursorTop, _Out_ bool& handled);

    bool HasDataboundText(_In_ CTextBlock* nativeTextBlock);

    _Check_return_ HRESULT Hyperlink_OnClick(_In_ CDependencyObject* nativeHost);

    _Check_return_ HRESULT PasswordBox_OnPasswordChangingHandler(_In_ CPasswordBox* const nativePasswordBox, _In_ bool passwordChanged);

    _Check_return_ HRESULT TextBox_OnBeforeTextChangingHandler(_In_ CTextBox* const nativeTextBox, _In_ xstring_ptr* newString, _Out_ BOOLEAN* wasCanceled);

    _Check_return_ HRESULT TextBox_OnSelectionChangingHandler(
        _In_ CDependencyObject* const nativeTextBox,
        _In_ long selectionStart,
        _In_ long selectionLength,
        _Out_ BOOLEAN* wasCanceled);

    _Check_return_ HRESULT RichEditBox_OnSelectionChangingHandler(
        _In_ CDependencyObject* const nativeRichEditBox,
        _In_ long selectionStart,
        _In_ long selectionLength,
        _Out_ BOOLEAN* wasCanceled);

    void PopCaretBrowsingDialog(_In_ IInspectable* xamlRoot);

    _Check_return_ HRESULT TextBox_QueueUpdateSelectionFlyoutVisibility(_In_ CDependencyObject* nativeControl);

    _Check_return_ HRESULT TextBlock_QueueUpdateSelectionFlyoutVisibility(_In_ CDependencyObject* nativeControl);

    _Check_return_ HRESULT RichEditBox_QueueUpdateSelectionFlyoutVisibility(_In_ CDependencyObject* nativeControl);

    _Check_return_ HRESULT RichTextBlock_QueueUpdateSelectionFlyoutVisibility(_In_ CDependencyObject* nativeControl);

    _Check_return_ HRESULT PasswordBox_QueueUpdateSelectionFlyoutVisibility(_In_ CDependencyObject* nativeControl);
}

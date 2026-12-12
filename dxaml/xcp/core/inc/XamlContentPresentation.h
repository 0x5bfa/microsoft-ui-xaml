// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CTextBlock;
class CValue;
class xstring_ptr;
struct PropertyChangedParams;
struct IInspectable;

namespace XamlContentPresentation
{
    _Check_return_ HRESULT ContentControl_OnContentChanged(_In_ CDependencyObject* nativeTarget, _In_ CValue* oldContentValue, _In_ CValue* newContentValue, _In_opt_ IInspectable* pValueOuter);

    _Check_return_ HRESULT ContentPresenter_BindDefaultTextBlock(_In_ CTextBlock* pTextBlock, _In_opt_ const xstring_ptr* pstrBindingPath);

    _Check_return_ HRESULT ContentPresenter_OnChildrenCleared(_In_ CDependencyObject* nativeTarget);

    _Check_return_ HRESULT ContentPresenter_OnContentTemplateChanged(_In_ CDependencyObject* target, _In_ const PropertyChangedParams& args);

    _Check_return_ HRESULT ContentPresenter_OnContentTemplateSelectorChanged(_In_ CDependencyObject* target, _In_ const PropertyChangedParams& args);

    _Check_return_ HRESULT DataTemplate_CreateElementFromFactory(_In_ CDependencyObject* nativeTemplate, _Outptr_result_maybenull_ CDependencyObject** ppResult);
}

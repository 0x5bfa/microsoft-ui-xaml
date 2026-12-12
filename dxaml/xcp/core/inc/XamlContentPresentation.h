// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CTextBlock;
class xstring_ptr;

namespace XamlContentPresentation
{
    _Check_return_ HRESULT ContentPresenter_BindDefaultTextBlock(_In_ CTextBlock* pTextBlock, _In_opt_ const xstring_ptr* pstrBindingPath);

    _Check_return_ HRESULT DataTemplate_CreateElementFromFactory(_In_ CDependencyObject* nativeTemplate, _Outptr_result_maybenull_ CDependencyObject** ppResult);
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlContentPresentation.h"
#include <ContentPresenter.g.h>
#include <DataTemplate.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlContentPresentation
{
    _Check_return_ HRESULT ContentPresenter_BindDefaultTextBlock(_In_ CTextBlock* pTextBlock, _In_opt_ const xstring_ptr* pstrBindingPath)
    {
        return DirectUI::ContentPresenter::BindDefaultTextBlock(pTextBlock, pstrBindingPath);
    }

    _Check_return_ HRESULT DataTemplate_CreateElementFromFactory(_In_ CDependencyObject* nativeTemplate, _Outptr_result_maybenull_ CDependencyObject** ppResult)
    {
        return DirectUI::DataTemplate::CreateElementFromFactory(nativeTemplate, ppResult);
    }
}

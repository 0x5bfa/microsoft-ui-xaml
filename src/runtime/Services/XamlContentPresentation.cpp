// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlContentPresentation.h"
#include <ContentControl.g.h>
#include <ContentPresenter.g.h>
#include <DataTemplate.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlContentPresentation
{
    _Check_return_ HRESULT ContentControl_OnContentChanged(_In_ CDependencyObject* nativeTarget, _In_ CValue* oldContentValue, _In_ CValue* newContentValue, _In_opt_ IInspectable* pValueOuter)
    {
        return DirectUI::ContentControl::OnContentChangedCallback(nativeTarget, oldContentValue, newContentValue, pValueOuter);
    }

    _Check_return_ HRESULT ContentPresenter_BindDefaultTextBlock(_In_ CTextBlock* pTextBlock, _In_opt_ const xstring_ptr* pstrBindingPath)
    {
        return DirectUI::ContentPresenter::BindDefaultTextBlock(pTextBlock, pstrBindingPath);
    }

    _Check_return_ HRESULT ContentPresenter_OnChildrenCleared(_In_ CDependencyObject* nativeTarget)
    {
        return DirectUI::ContentPresenter::OnChildrenCleared(nativeTarget);
    }

    _Check_return_ HRESULT ContentPresenter_OnContentTemplateChanged(_In_ CDependencyObject* target, _In_ const PropertyChangedParams& args)
    {
        return DirectUI::ContentPresenter::OnContentTemplateChangedCallback(target, args);
    }

    _Check_return_ HRESULT ContentPresenter_OnContentTemplateSelectorChanged(_In_ CDependencyObject* target, _In_ const PropertyChangedParams& args)
    {
        return DirectUI::ContentPresenter::OnContentTemplateSelectorChangedCallback(target, args);
    }

    _Check_return_ HRESULT DataTemplate_CreateElementFromFactory(_In_ CDependencyObject* nativeTemplate, _Outptr_result_maybenull_ CDependencyObject** ppResult)
    {
        return DirectUI::DataTemplate::CreateElementFromFactory(nativeTemplate, ppResult);
    }
}

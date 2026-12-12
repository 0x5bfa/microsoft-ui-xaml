// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlPropertyProjection.h"
#include <FrameworkElement.g.h>
#include <TemplateBindingExpression.h>
#include <ExternalObjectReference.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlPropertyProjection
{
    _Check_return_ HRESULT SetTemplateBinding(_In_ CDependencyObject* source, _In_ const CDependencyProperty* sourceProperty, _In_ CDependencyObject* target, _In_ const CDependencyProperty* targetProperty)
    {
        return DirectUI::TemplateBindingExpression::SetTemplateBinding(source, sourceProperty, target, targetProperty);
    }

    _Check_return_ HRESULT GetCustomTypeIndex(
        _In_ CDependencyObject* target,
        _Out_ KnownTypeIndex* typeID)
    {
        HRESULT hr = S_OK;
        ctl::ComPtr<DependencyObject> spDO;
        const CClassInfo* pType = nullptr;

        IFC(DirectUI::DependencyObject::GetRuntimeInterface(target, &spDO));

        IFC(MetadataAPI::GetClassInfoFromObject_SkipWinRTPropertyOtherType(ctl::as_iinspectable(spDO.Get()), &pType));
        IFCPTR(pType);

        *typeID = pType->GetIndex();

    Cleanup:
        RRETURN(hr);
    }

    _Check_return_ HRESULT GetCustomTypeFullName(
        _In_ CDependencyObject* target,
        _Out_ xstring_ptr* pstrFullName)
    {
        HRESULT hr = S_OK;
        ctl::ComPtr<DependencyObject> spDO;
        const CClassInfo* pType = nullptr;

        pstrFullName->Reset();

        IFCPTR(target);

        IFC(DirectUI::DependencyObject::GetRuntimeInterface(target, &spDO));

        // Only retrieve the type name for custom types.
        if (spDO->IsComposed())
        {
            IFC(MetadataAPI::GetClassInfoFromObject_SkipWinRTPropertyOtherType(ctl::as_iinspectable(spDO.Get()), &pType));
            *pstrFullName = pType->GetFullName();
        }

    Cleanup:
        RRETURN(hr);
    }

    _Check_return_ HRESULT HaveSameType(
        _In_ CDependencyObject* nativeObject1,
        _In_ CDependencyObject* nativeObject2,
        _Out_ bool* areEqual)
    {
        HRESULT hr = S_OK;
        DependencyObject* pDO1 = NULL;
        DependencyObject* pDO2 = NULL;

        IInspectable *pValue1 = NULL;
        IInspectable *pValue2 = NULL;

        const CClassInfo* pType1 = NULL;
        const CClassInfo* pType2 = NULL;

        IFC(DirectUI::DependencyObject::GetRuntimeInterface(nativeObject1, &pDO1));
        IFC(DirectUI::DependencyObject::GetRuntimeInterface(nativeObject2, &pDO2));

        CValueBoxer::UnwrapExternalObjectReferenceIfPresent(ctl::as_iinspectable(pDO1), &pValue1);
        CValueBoxer::UnwrapExternalObjectReferenceIfPresent(ctl::as_iinspectable(pDO2), &pValue2);

        IFC(DirectUI::MetadataAPI::GetClassInfoFromObject_SkipWinRTPropertyOtherType(pValue1, &pType1));
        IFC(DirectUI::MetadataAPI::GetClassInfoFromObject_SkipWinRTPropertyOtherType(pValue2, &pType2));

        *areEqual = pType1 == pType2;

    Cleanup:
        ctl::release_interface(pDO1);
        ctl::release_interface(pDO2);
        ReleaseInterface(pValue1);
        ReleaseInterface(pValue2);
        RRETURN(hr);
    }

    _Check_return_ HRESULT SetDataContext(
        _In_ CFrameworkElement* pElement,
        _In_ CValue* pValue)
    {
        HRESULT hr = S_OK;
        DependencyObject *pDO = NULL;
        IFrameworkElement *pFE = NULL;
        IInspectable *pUnboxedValue = NULL;

        IFC(CValueBoxer::UnboxObjectValue(pValue, NULL, &pUnboxedValue));

        IFC(DirectUI::DependencyObject::GetRuntimeInterface(pElement, &pDO));

        IFC(ctl::do_query_interface(pFE, pDO));

        IFC(pFE->put_DataContext(pUnboxedValue));

    Cleanup:
        ReleaseInterface(pUnboxedValue);
        ReleaseInterface(pFE);
        ctl::release_interface(pDO);

        RRETURN(hr);
    }

    _Check_return_ HRESULT ClearDataContext(
        _In_ CFrameworkElement* pElement)
    {
        HRESULT hr = S_OK;
        DependencyObject *pDO = NULL;

        IFC(DirectUI::DependencyObject::GetRuntimeInterface(pElement, &pDO));
        IFC(pDO->ClearValue(
            MetadataAPI::GetDependencyPropertyByIndex(KnownPropertyIndex::FrameworkElement_DataContext)));

    Cleanup:
        ctl::release_interface(pDO);
        RRETURN(hr);
    }

    _Check_return_ HRESULT ExternalObjectReference_GetTarget(_In_ CDependencyObject* pDO, _Outptr_opt_result_maybenull_ IInspectable** ppTarget)
    {
        return DirectUI::ExternalObjectReference::GetTarget(pDO, ppTarget);
    }

    _Check_return_ HRESULT SetBinding(_In_ CDependencyObject* source, _In_ HSTRING path, _In_ CDependencyObject* target, KnownPropertyIndex targetPropertyIndex)
    {
        return DXamlCore::SetBindingCore(source, path, target, targetPropertyIndex);
    }
}

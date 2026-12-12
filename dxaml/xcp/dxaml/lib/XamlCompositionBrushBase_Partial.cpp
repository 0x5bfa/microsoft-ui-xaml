// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlCompositionBrushBase.g.h"
#include "XamlCompositionBrush.h"
#include "UIElement.g.h"

using namespace DirectUI;
using namespace DirectUISynonyms;

_Check_return_ HRESULT
XamlCompositionBrushBase::get_CompositionBrushImpl(_Outptr_result_maybenull_ WUComp::ICompositionBrush** ppValue)
{
    CXamlCompositionBrush* coreBrush = static_cast<CXamlCompositionBrush*>(GetHandle());
    IFC_RETURN(coreBrush->GetCompositionBrush(nullptr, nullptr, ppValue));

    return S_OK;
}

_Check_return_ HRESULT
XamlCompositionBrushBase::put_CompositionBrushImpl(_In_opt_ WUComp::ICompositionBrush* pValue)
{
    CXamlCompositionBrush* coreBrush = static_cast<CXamlCompositionBrush*>(GetHandle());
    coreBrush->SetCompositionBrush(pValue);

    return S_OK;
}


// Default implementation
_Check_return_ HRESULT
XamlCompositionBrushBase::OnConnectedImpl()
{
    return S_OK;
}

_Check_return_ HRESULT CXamlCompositionBrush::NotifyConnected()
{
    ctl::ComPtr<DependencyObject> instance;
    ctl::ComPtr<XamlCompositionBrushBase> brush;
    IFC_RETURN(DependencyObject::GetRuntimeInterface(this, &instance));
    IFC_RETURN(instance.As(&brush));
    IFC_RETURN(brush->OnConnectedProtected());
    return S_OK;
}

// Default implementation (no app-level cleanup)
_Check_return_ HRESULT
XamlCompositionBrushBase::OnDisconnectedImpl()
{
    return S_OK;
}

_Check_return_ HRESULT CXamlCompositionBrush::NotifyDisconnected()
{
    ctl::ComPtr<DependencyObject> instance;
    ctl::ComPtr<XamlCompositionBrushBase> brush;
    IFC_RETURN(DependencyObject::GetRuntimeInterface(this, &instance));
    IFC_RETURN(instance.As(&brush));
    IFC_RETURN(brush->OnDisconnectedProtected());
    return S_OK;
}

_Check_return_ HRESULT
CXamlCompositionBrush::NotifyElementConnected(_In_ CDependencyObject* connectedElement)
{
    ctl::ComPtr<XamlCompositionBrushBase> thisPeer;
    IFC_RETURN(DirectUI::DependencyObject::GetRuntimeInterface<XamlCompositionBrushBase>(this, &thisPeer));

    if (thisPeer->GetPrivateOverridesNoRef())
    {
        ctl::ComPtr<UIElement> elementPeer;
        IFC_RETURN(DirectUI::DependencyObject::GetRuntimeInterface<UIElement>(connectedElement, &elementPeer));

        IFC_RETURN(thisPeer->GetPrivateOverridesNoRef()->OnElementConnected(elementPeer.Get()));
    }

    return S_OK;
}

bool CXamlCompositionBrush::HasConnectionOverrides()
{
    ctl::ComPtr<XamlCompositionBrushBase> thisPeer;
    IFCFAILFAST(DirectUI::DependencyObject::GetRuntimeInterface<XamlCompositionBrushBase>(this, &thisPeer));
    return thisPeer->GetPrivateOverridesNoRef() != nullptr;
}

IXamlCompositionBrushBaseOverridesPrivate* XamlCompositionBrushBase::GetPrivateOverridesNoRef()
{
    if (!m_didQueryForPrivateOverrides)
    {
        ctl::ComPtr<xaml_media::IXamlCompositionBrushBaseOverridesPrivate> thisAsPrivateOverrides;
        // It's OK if this fails, we just won't call the private overrides in this case
        thisAsPrivateOverrides.Attach(ctl::query_interface<IXamlCompositionBrushBaseOverridesPrivate>(this));

        m_privateOverridesNoRef = thisAsPrivateOverrides.Get();
        m_didQueryForPrivateOverrides = true;
    }
    return m_privateOverridesNoRef;
}

_Check_return_ HRESULT XamlCompositionBrushBase::SetBrushForXamlRootImpl(
    _In_ IInspectable* contentRoot,
    _In_ WUComp::ICompositionBrush* brush)
{
    ctl::ComPtr<xaml::IXamlRoot> contentRootPeer;
    IFC_RETURN(contentRoot->QueryInterface(IID_PPV_ARGS(&contentRootPeer)));

    ctl::ComPtr<xaml::IUIElement> root;
    VERIFYHR(contentRootPeer->get_Content(&root));
    CContentRoot* coreContentRoot = VisualTree::GetContentRootForElement(static_cast<UIElement*>(root.Get())->GetHandle());

    CXamlCompositionBrush* coreBrush = static_cast<CXamlCompositionBrush*>(GetHandle());
    coreBrush->SetBrushForContentRoot(coreContentRoot, brush);

    return S_OK;
}

_Check_return_ HRESULT XamlCompositionBrushBase::GetBrushForXamlRootImpl(
    _In_ IInspectable* contentRoot,
    _Outptr_result_maybenull_ WUComp::ICompositionBrush** ppBrush)
{
    *ppBrush = nullptr;

    ctl::ComPtr<xaml::IXamlRoot> contentRootPeer;
    IFC_RETURN(contentRoot->QueryInterface(IID_PPV_ARGS(&contentRootPeer)));

    ctl::ComPtr<xaml::IUIElement> root;
    VERIFYHR(contentRootPeer->get_Content(&root));
    CContentRoot* coreContentRoot = VisualTree::GetContentRootForElement(static_cast<UIElement*>(root.Get())->GetHandle());

    CXamlCompositionBrush* coreBrush = static_cast<CXamlCompositionBrush*>(GetHandle());

    WUComp::ICompositionBrush* pBrush = coreBrush->GetBrushForContentRootNoRef(coreContentRoot);
    SetInterface(*ppBrush, pBrush);

    return S_OK;
}

_Check_return_ HRESULT XamlCompositionBrushBase::ClearCompositionBrushMapImpl()
{
    CXamlCompositionBrush* coreBrush = static_cast<CXamlCompositionBrush*>(GetHandle());
    coreBrush->ClearCompositionBrushMap();
    return S_OK;
}

_Check_return_ HRESULT XamlCompositionBrushBase::ClearBrushForXamlRootImpl(
    _In_ IInspectable* contentRoot,
    _In_ WUComp::ICompositionBrush* brush)
{
    ctl::ComPtr<xaml::IXamlRoot> contentRootPeer;
    IFC_RETURN(contentRoot->QueryInterface(IID_PPV_ARGS(&contentRootPeer)));

    ctl::ComPtr<xaml::IUIElement> root;
    VERIFYHR(contentRootPeer->get_Content(&root));
    CContentRoot* coreContentRoot = VisualTree::GetContentRootForElement(static_cast<UIElement*>(root.Get())->GetHandle());

    CXamlCompositionBrush* coreBrush = static_cast<CXamlCompositionBrush*>(GetHandle());
    coreBrush->ClearBrushForContentRoot(coreContentRoot, brush);

    return S_OK;
}
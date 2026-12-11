// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "TimeMgr.h"
#include <CColor.h>
#include <GraphicsUtility.h>
#include "SolidColorBrush.g.h"
#include "UnifiedFrameworkObject.h"

//------------------------------------------------------------------------
//
//  Synopsis:
//      Creates an instance of the base brush class.
//
//------------------------------------------------------------------------
_Check_return_ HRESULT
CSolidColorBrush::Create(
    _Outptr_ CDependencyObject **ppObject,
    _In_ CREATEPARAMETERS *pCreate
)
{
    using Object = DirectUI::UnifiedFrameworkObject<CSolidColorBrush, DirectUI::SolidColorBrush, false>;
    std::unique_ptr<CSolidColorBrush> brush(Object::Allocate(pCreate->m_outer, pCreate->m_pCore));
    CDependencyObject* initialized = nullptr;
    IFC_RETURN(ValidateAndInit(brush.get(), &initialized));

    if (pCreate->m_value.GetType() == valueString || pCreate->m_value.GetType() == valueColor)
    {
        IFC_RETURN(brush->FromStringOrColor(pCreate));
    }
    *ppObject = brush.release();
    return S_OK;
}

_Check_return_ HRESULT CSolidColorBrush::Clone(_Outptr_ CNoParentShareableDependencyObject** clone)
{
    using Object = DirectUI::UnifiedFrameworkObject<CSolidColorBrush, DirectUI::SolidColorBrush, false>;
    HRESULT hr = S_OK;
    xref_ptr<CSolidColorBrush> brush;
    brush.attach(Object::Allocate(nullptr, *this, hr));
    IFC_RETURN(hr);
    IFC_RETURN(brush->ClonePropertySetField(this));
    *clone = brush.detach();
    return S_OK;
}

_Check_return_ HRESULT CTransparentUnoptimizedBrush::Create(
    _Outptr_ CDependencyObject** object, _In_ CREATEPARAMETERS* parameters)
{
    using Object = DirectUI::UnifiedFrameworkObject<CTransparentUnoptimizedBrush, DirectUI::SolidColorBrush, false>;
    std::unique_ptr<CSolidColorBrush> brush(Object::Allocate(parameters->m_outer, parameters->m_pCore));
    IFC_RETURN(ValidateAndInit(brush.get(), object));
    brush.release();
    return S_OK;
}

//------------------------------------------------------------------------
//
//  Synopsis:
//      Creates an instance of a brush object from string or color
//
//------------------------------------------------------------------------
_Check_return_ HRESULT
CSolidColorBrush::FromStringOrColor(
        _In_ CREATEPARAMETERS *pCreate
        )
{
    ASSERT(pCreate->m_value.GetType() == valueString || pCreate->m_value.GetType() == valueColor);

    HRESULT hr = S_OK;
    CDependencyObject *prgb = nullptr;

    //Parse the color from the string

    if (pCreate->m_value.GetType() == valueString)
    {
        CValue value;
        IFC(CColor::Create(&prgb, pCreate));
        value.WrapObjectNoRef(prgb);
        IFC(SetValue(GetContentProperty(), value));
    }
    else
    {
        // TODO: Can we directly set it into field?
        IFC(SetValue(GetContentProperty(), pCreate->m_value));
    }

Cleanup:
    ReleaseInterface(prgb);
    return hr;
}

//------------------------------------------------------------------------
//
//  Synopsis:
//      Ensures a PAL brush exists and is up-to-date.
//
//------------------------------------------------------------------------
_Check_return_ HRESULT
CSolidColorBrush::UpdateAcceleratedBrush(
    _In_ const D2DRenderParams &renderParams
    )
{
    IPALAcceleratedSolidColorBrush *pPALSolidColorBrush = reinterpret_cast<IPALAcceleratedSolidColorBrush *>(m_pPALBrush);

    if (!pPALSolidColorBrush || pPALSolidColorBrush->GetColor() != m_rgb)
    {
        IFC_RETURN(CreateAcceleratedBrush(renderParams, &m_pPALBrush));
    }

    IFC_RETURN(CBrush::UpdateAcceleratedBrush(renderParams));

    return S_OK;
}

//------------------------------------------------------------------------
//
//  Synopsis:
//      Creates a D2D brush.
//
//------------------------------------------------------------------------
_Check_return_ HRESULT CSolidColorBrush::CreateAcceleratedBrush(
    _In_ const D2DRenderParams& renderParams,
    _Outptr_ IPALAcceleratedBrush **ppBrush
    )
{
    HRESULT hr = S_OK;
    IPALAcceleratedBrush *pPALBrush = nullptr;

    IFC(renderParams.GetD2DRenderTarget()->CreateSolidColorBrush(
        m_rgb,
        GetOpacity(),
        &pPALBrush
        ));

    ReplaceInterface(*ppBrush, pPALBrush);

Cleanup:
    ReleaseInterface(pPALBrush);
    return hr;
}

//------------------------------------------------------------------------
//
//  Synopsis:
//      Returns the print brush corresponding to this brush.
//
//------------------------------------------------------------------------
_Check_return_ HRESULT
CSolidColorBrush::GetPrintBrush(
    _In_ const D2DRenderParams &printParams,
    _Outptr_ IPALAcceleratedBrush **ppBrush
    )
{
    return CreateAcceleratedBrush(printParams, ppBrush);
}


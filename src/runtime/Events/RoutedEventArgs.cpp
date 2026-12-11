// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "RoutedEventArgs.h"
#include "palthread.h" // uses PAL_Interlocked*

CRoutedEventArgs::CRoutedEventArgs()
    : CEventArgs()
#ifdef DBG
    , m_threadId(::GetCurrentThreadId())
#endif
{
}

CRoutedEventArgs::~CRoutedEventArgs()
{
#ifdef DBG
    ASSERT(m_threadId == ::GetCurrentThreadId());
#endif
    if (m_pSource)
    {
        m_pSource->UnpegManagedPeer();
        ReleaseInterface(m_pSource);
    }
    ReleaseInterface(m_pPinnedArguments);
}

HRESULT STDMETHODCALLTYPE CRoutedEventArgs::QueryInterface(REFIID iid, _Outptr_ void** result)
{
    if (m_pPinnedArguments)
    {
        IFC_RETURN(m_pPinnedArguments->QueryInterface(iid, result));
    }
    else
    {
        IFC_RETURN(CEventArgs::QueryInterface(iid, result));
    }
    return S_OK;
}

_Check_return_ HRESULT CRoutedEventArgs::PinForDispatch()
{
    if (m_pPinnedArguments == nullptr)
    {
        IFC_RETURN(QueryInterface(IID_IInspectable, reinterpret_cast<void**>(&m_pPinnedArguments)));
    }
    else
    {
        // We only expect to be pegged once.
        ASSERT(FALSE);
        IFC_RETURN(E_FAIL);
    }
    return S_OK;
}

void CRoutedEventArgs::UnpinAfterDispatch()
{
    ReleaseInterface(m_pPinnedArguments);
}

_Check_return_ HRESULT CRoutedEventArgs::get_Source(_Outptr_ CDependencyObject** ppSource)
{
    SetInterface(*ppSource, m_pSource);
    RRETURN(S_OK);
}

_Check_return_ HRESULT CRoutedEventArgs::put_Source(_In_ CDependencyObject* pSource)
{
    if (m_pSource)
    {
        m_pSource->UnpegManagedPeer();
        ReleaseInterface(m_pSource);
    }

    if (pSource)
    {
        IFC_RETURN(pSource->PegManagedPeer());
        SetInterface(m_pSource, pSource);
    }

    return S_OK;
}

ULONG STDMETHODCALLTYPE CEventArgs::AddRef()
{
    XUINT32 cRef = PAL_InterlockedIncrement((XINT32 *)&m_cRef);
    return cRef;
}

ULONG STDMETHODCALLTYPE CEventArgs::Release()
{
    XUINT32 cRef = PAL_InterlockedDecrement((XINT32 *)&m_cRef);

    if (cRef == 0)
    {
        if (m_allocation)
        {
            m_allocation->DestroyNative();
        }
        else
        {
            delete this;
        }
    }

    return cRef;
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "FrameworkEventArgs.h"
#include "UnifiedEventArgs.h"

using namespace DirectUI;

// Constructors/destructors.
DirectUI::EventArgs::EventArgs() = default;

DirectUI::EventArgs::~EventArgs()
{
}

_Check_return_ HRESULT DirectUI::EventArgs::ActivateRuntimeEventArgs(_In_opt_ IInspectable* outer, _Outptr_ IInspectable** result)
{
    return UnifiedEventArgs<CEventArgs, EventArgs>::Activate(outer, result);
}

HRESULT DirectUI::EventArgs::QueryInterfaceImpl(_In_ REFIID iid, _Outptr_ void** ppObject)
{
    if (InlineIsEqualGUID(iid, __uuidof(DirectUI::EventArgs)))
    {
        *ppObject = static_cast<DirectUI::EventArgs*>(this);
    }
    else
    {
        RRETURN(__super::QueryInterfaceImpl(iid, ppObject));
    }

    AddRefOuter();
    RRETURN(S_OK);
}

_Check_return_ HRESULT DirectUI::EventArgs::GetEventStateNoRef(_Outptr_ CEventArgs** state)
{
    *state = nullptr;
    IFC_RETURN(CheckThread());
    if (!m_eventState)
    {
        IFC_RETURN(RO_E_CLOSED);
    }
    *state = m_eventState.get();
    return S_OK;
}

_Check_return_ HRESULT DirectUI::EventArgs::CopyEventState(_Outptr_ CEventArgs** state)
{
    IFC_RETURN(GetEventStateNoRef(state));
    (*state)->AddRef();
    return S_OK;
}

_Check_return_ HRESULT DirectUI::EventArgs::EndShutdown()
{
    if (auto state = m_eventState.detach())
    {
        state->Release();
    }
    return S_OK;
}

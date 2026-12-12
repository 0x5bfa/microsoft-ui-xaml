// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "WeakReferenceImpl.h"
#include <wil/resource.h>

IFACEMETHODIMP ctl::Details::WeakReferenceImpl::Resolve(_In_ REFIID iid, _Outptr_opt_ IInspectable** objectReference)
{
    IFCPTR_RETURN(objectReference);
    *objectReference = nullptr;
    if (TryAddStrongReference())
    {
        // The temporary reference can become the last reference during QueryInterface.
        // Release it through ComBase so final release still runs on the owning thread.
        const auto releaseSource = wil::scope_exit([source = m_source] { source->ReleaseDirect(); });
        IFC_RETURN(ctl::as_iunknown(m_source)->QueryInterface(iid, reinterpret_cast<void**>(objectReference)));
    }
    return S_OK;
}

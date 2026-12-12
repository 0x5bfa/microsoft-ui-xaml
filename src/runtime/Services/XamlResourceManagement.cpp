// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlResourceManagement.h"
#include <FrameworkApplication_partial.h>
#include <Microsoft.Windows.ApplicationModel.Resources.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlResourceManagement
{
    _Check_return_ HRESULT
    GetResourceManagerOverrideFromApp(_Out_ wrl::ComPtr<mwar::IResourceManager>& resourceManager)
    {
        if (auto frameworkApp = FrameworkApplication::GetCurrentNoRef())
        {
            IFC_RETURN(frameworkApp->RaiseResourceManagerRequestedEvent(resourceManager));
        }

        return S_OK;
    }
}

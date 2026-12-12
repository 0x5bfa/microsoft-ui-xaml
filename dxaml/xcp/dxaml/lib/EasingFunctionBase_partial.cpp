// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "EasingFunctionBase_partial.h"
#include <EasingFunctions.h>

using namespace DirectUI;
using namespace xaml;

_Check_return_ HRESULT DirectUI::EasingFunctionBase::EaseImpl(_In_ DOUBLE normalizedTime, _Out_ DOUBLE* returnValue)
{
    IFCPTR_RETURN(returnValue);
    const auto easing = static_cast<CEasingFunctionBase*>(GetHandle());
    *returnValue = static_cast<double>(easing->Ease(static_cast<float>(normalizedTime)));
    return S_OK;
}


// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minwindef.h>
#include <minxcptypes.h>
#include <sal.h>
#include <winerror.h>

namespace XamlRuntimeLifetime
{
    _Check_return_ HRESULT CollectGarbage();

    _Check_return_ HRESULT ReportUnhandledError(_In_ XUINT32 hr);

    _Check_return_ HRESULT IsShuttingDown(_Out_ bool* pIsDXamlCoreShuttingDown);

    void ProcessFrame();
}

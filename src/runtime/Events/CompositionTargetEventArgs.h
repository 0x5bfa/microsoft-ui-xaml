// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <NamespaceAliases.h>
#include <fwd/windows.foundation.h>

struct IInspectable;

namespace DirectUI
{
    _Check_return_ HRESULT CreateRenderingEventArgs(wf::TimeSpan renderingTime, _Outptr_ IInspectable** eventArgs);
    _Check_return_ HRESULT CreateRenderedEventArgs(wf::TimeSpan frameDuration, _Outptr_ IInspectable** eventArgs);
}

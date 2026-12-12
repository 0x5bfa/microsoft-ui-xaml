// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <NamespaceAliases.h>
#include <fwd/microsoft.ui.xaml.h>

struct XSIZEF;

namespace DirectUI
{
    _Check_return_ HRESULT CreateSizeChangedEventArgs(
        const XSIZEF& previousSize, const XSIZEF& newSize, _Outptr_ xaml::ISizeChangedEventArgs** eventArgs);
}

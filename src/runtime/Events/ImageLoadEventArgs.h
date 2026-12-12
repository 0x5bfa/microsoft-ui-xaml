// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <EnumDefs.g.h>

struct IInspectable;

namespace DirectUI
{
    _Check_return_ HRESULT CreateSvgImageSourceOpenedEventArgs(_Outptr_ IInspectable** args);
    _Check_return_ HRESULT CreateSvgImageSourceFailedEventArgs(SvgImageSourceLoadStatus status, _Outptr_ IInspectable** args);
    _Check_return_ HRESULT CreateLoadedImageSourceLoadCompletedEventArgs(LoadedImageSourceLoadStatus status, _Outptr_ IInspectable** args);
}

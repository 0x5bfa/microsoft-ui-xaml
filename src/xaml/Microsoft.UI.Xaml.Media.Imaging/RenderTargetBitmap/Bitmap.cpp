// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media.Imaging/RenderTargetBitmap/RenderTargetBitmap.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
#define WINUI_XAML_BITMAP
#include "xaml/Microsoft.UI.Xaml.Media.Imaging/RenderTargetBitmap/RenderTargetBitmap.cpp"
#undef WINUI_XAML_BITMAP
}

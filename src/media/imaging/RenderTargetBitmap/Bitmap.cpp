// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "media/imaging/RenderTargetBitmap/RenderTargetBitmap.h"
#include "framework/UIElement/UIElement.h"
#include "core/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
#define WINUI_XAML_BITMAP
#include "media/imaging/RenderTargetBitmap/RenderTargetBitmap.cpp"
#undef WINUI_XAML_BITMAP
}

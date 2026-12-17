// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ItemsRepeater/ItemsRepeater.h"
#include "controls/ItemCollectionTransition/ItemCollectionTransition.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_TRANSITIONS
#include "controls/ItemsRepeater/ItemsRepeater.cpp"
#undef WINUI_XAML_FROM_TRANSITIONS
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#include "controls/InputValidationContext/InputValidationContext.h"
#include "controls/InputValidationError/InputValidationError.h"
#include "data/CollectionViewSource/CollectionView.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Error templates bind to ErrorMessage on an item or to
    // ValidationErrors[0].ErrorMessage on the owning control.
#define WINUI_XAML_INPUTVALIDATIONPROPERTIES
#include "controls/InputValidationError/InputValidationError.cpp"
#undef WINUI_XAML_INPUTVALIDATIONPROPERTIES

#define WINUI_XAML_INPUTVALIDATIONPROPERTIES
#include "controls/InputValidationContext/InputValidationContext.cpp"
#undef WINUI_XAML_INPUTVALIDATIONPROPERTIES
}

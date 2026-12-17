// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#include "xaml/Microsoft.UI.Xaml.Controls/InputValidationContext/InputValidationContext.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InputValidationError/InputValidationError.h"
#include "xaml/Microsoft.UI.Xaml.Data/CollectionViewSource/CollectionView.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Error templates bind to ErrorMessage on an item or to
    // ValidationErrors[0].ErrorMessage on the owning control.
#define WINUI_XAML_INPUTVALIDATIONPROPERTIES
#include "xaml/Microsoft.UI.Xaml.Controls/InputValidationError/InputValidationError.cpp"
#undef WINUI_XAML_INPUTVALIDATIONPROPERTIES

#define WINUI_XAML_INPUTVALIDATIONPROPERTIES
#include "xaml/Microsoft.UI.Xaml.Controls/InputValidationContext/InputValidationContext.cpp"
#undef WINUI_XAML_INPUTVALIDATIONPROPERTIES
}

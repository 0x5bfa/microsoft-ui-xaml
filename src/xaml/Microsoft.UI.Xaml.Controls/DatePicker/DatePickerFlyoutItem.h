// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DatePickerFlyoutItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DatePickerFlyoutItem : generated::DatePickerFlyoutItemT<DatePickerFlyoutItem>
    {
        using TypeName = winrt::Windows::UI::Xaml::Interop::TypeName;
        Data::ICustomProperty GetCustomProperty(hstring const&);
        Data::ICustomProperty GetIndexedProperty(hstring const&, TypeName const&);
        TypeName Type();
        hstring GetStringRepresentation();
    };
}

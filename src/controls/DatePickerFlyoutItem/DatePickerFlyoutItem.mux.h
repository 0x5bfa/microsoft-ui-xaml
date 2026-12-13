// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DatePickerFlyoutItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DatePickerFlyoutItem : generated::DatePickerFlyoutItemT<DatePickerFlyoutItem>
    {
        using TypeName = winrt::Windows::UI::Xaml::Interop::TypeName;
        Data::ICustomProperty GetCustomProperty(hstring const&) { return nullptr; }
        Data::ICustomProperty GetIndexedProperty(hstring const&, TypeName const&) { return nullptr; }
        TypeName Type()
        {
            return { L"Microsoft.UI.Xaml.Controls.DatePickerFlyoutItem", winrt::Windows::UI::Xaml::Interop::TypeKind::Primitive };
        }
        hstring GetStringRepresentation()
        {
            auto first = PrimaryText(), second = SecondaryText();
            if (first.empty()) return second;
            return second.empty() ? first : first + L" " + second;
        }
    };
}

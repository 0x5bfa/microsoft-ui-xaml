// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.DatePickerFlyoutItem.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Data::ICustomProperty DatePickerFlyoutItem::GetCustomProperty(hstring const&) { return nullptr; }

    Data::ICustomProperty DatePickerFlyoutItem::GetIndexedProperty(hstring const&, TypeName const&) { return nullptr; }

    DatePickerFlyoutItem::TypeName DatePickerFlyoutItem::Type()
    {
            return { L"Microsoft.UI.Xaml.Controls.DatePickerFlyoutItem", winrt::Windows::UI::Xaml::Interop::TypeKind::Primitive };
        }

    hstring DatePickerFlyoutItem::GetStringRepresentation()
    {
            auto first = PrimaryText(), second = SecondaryText();
            if (first.empty()) return second;
            return second.empty() ? first : first + L" " + second;
        }
}

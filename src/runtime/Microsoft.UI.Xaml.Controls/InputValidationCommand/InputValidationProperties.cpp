// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#include "runtime/Microsoft.UI.Xaml.Controls/InputValidationContext/InputValidationContext.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InputValidationError/InputValidationError.mux.h"
#include "runtime/Microsoft.UI.Xaml.Data/CollectionViewSource/CollectionView.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Error templates bind to ErrorMessage on an item or to
    // ValidationErrors[0].ErrorMessage on the owning control.
    Data::ICustomProperty InputValidationError::GetCustomProperty(hstring const& property)
    {
        if (property == L"ErrorMessage")
            return make<Data::implementation::views::Member>(property, [](mux::runtime::Object const& item)
            {
                return box_value(item.as<Controls::InputValidationError>().ErrorMessage());
            }, L"String");
        return nullptr;
    }

    Data::ICustomProperty InputValidationContext::GetCustomProperty(hstring const& property)
    {
        if (property == L"MemberName")
            return make<Data::implementation::views::Member>(property, [](mux::runtime::Object const& item)
            {
                return box_value(item.as<Controls::InputValidationContext>().MemberName());
            }, L"String");
        if (property == L"IsInputRequired")
            return make<Data::implementation::views::Member>(property, [](mux::runtime::Object const& item)
            {
                return box_value(item.as<Controls::InputValidationContext>().IsInputRequired());
            }, L"Boolean");
        return nullptr;
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INPUTVALIDATIONPROPERTIES)
    Data::ICustomProperty InputValidationError::GetCustomProperty(hstring const& property)
    {
        if (property == L"ErrorMessage")
            return make<Data::implementation::views::Member>(property, [](mux::runtime::Object const& item)
            {
                return box_value(item.as<Controls::InputValidationError>().ErrorMessage());
            }, L"String");
        return nullptr;
    }
#else
#include "Controls.InputValidationError.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InputValidationError::InputValidationError(hstring const& errorMessage) : message(errorMessage) {}

    hstring InputValidationError::ErrorMessage() const { tracking.check_thread(); return message; }

    mux::runtime::TypeName InputValidationError::Type() const
    {
            return { L"Microsoft.UI.Xaml.Controls.InputValidationError", winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata };
        }

    Data::ICustomProperty InputValidationError::GetIndexedProperty(hstring const&, mux::runtime::TypeName const&) { return nullptr; }

    hstring InputValidationError::GetStringRepresentation() const { return ErrorMessage(); }
}
#endif

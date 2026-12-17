// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INPUTVALIDATIONPROPERTIES)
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
#else
#include "Controls.InputValidationContext.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InputValidationContext::InputValidationContext(hstring const& memberName, bool isRequired) : name(memberName), required(isRequired) {}

    hstring InputValidationContext::MemberName() const { tracking.check_thread(); return name; }

    bool InputValidationContext::IsInputRequired() const { tracking.check_thread(); return required; }

    mux::runtime::TypeName InputValidationContext::Type() const
    {
            return { L"Microsoft.UI.Xaml.Controls.InputValidationContext", winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata };
        }

    Data::ICustomProperty InputValidationContext::GetIndexedProperty(hstring const&, mux::runtime::TypeName const&) { return nullptr; }

    hstring InputValidationContext::GetStringRepresentation() const { return MemberName(); }
}
#endif

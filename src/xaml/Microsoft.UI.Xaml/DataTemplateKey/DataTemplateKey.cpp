// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DataTemplateKey.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    DataTemplateKey::DataTemplateKey(Object const& value) { DataType(value); }

    DataTemplateKey::Object DataTemplateKey::DataType() { return type.get(); }

    void DataTemplateKey::DataType(Object const& value)
    {
            type.set(value ? value.as<winrt::Windows::Foundation::IReference<mux::runtime::TypeName>>() : nullptr);
        }
}

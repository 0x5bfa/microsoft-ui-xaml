// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "PropertyMetadata.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    PropertyMetadata::PropertyMetadata(Value const& value, Callback const& callback ) : value(value), callback(callback) {}

    PropertyMetadata::PropertyMetadata(Creator const& factory, Callback const& callback) : creator(factory), callback(callback) {}

    Xaml::PropertyMetadata PropertyMetadata::Create(Value const& value, Callback const& callback )
    {
            return make<PropertyMetadata>(value, callback);
        }

    Xaml::PropertyMetadata PropertyMetadata::Create(Creator const& factory, Callback const& callback )
    {
            return make<PropertyMetadata>(factory, callback);
        }

    PropertyMetadata::Value PropertyMetadata::DefaultValue() { return value; }

    PropertyMetadata::Creator PropertyMetadata::CreateDefaultValueCallback() { return creator; }
}

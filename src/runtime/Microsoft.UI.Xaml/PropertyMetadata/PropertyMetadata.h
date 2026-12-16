// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "PropertyMetadata.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct PropertyMetadata : PropertyMetadataT<PropertyMetadata>
    {
        using Callback = Xaml::PropertyChangedCallback;
        using Creator = Xaml::CreateDefaultValueCallback;
        using Value = mux::runtime::Object;
        PropertyMetadata(Value const& value, Callback const& callback = nullptr) : value(value), callback(callback) {}
        PropertyMetadata(Creator const& factory, Callback const& callback) : creator(factory), callback(callback) {}
        static Xaml::PropertyMetadata Create(Value const& value, Callback const& callback = nullptr)
        {
            return make<PropertyMetadata>(value, callback);
        }
        static Xaml::PropertyMetadata Create(Creator const& factory, Callback const& callback = nullptr)
        {
            return make<PropertyMetadata>(factory, callback);
        }
        Value DefaultValue() { return value; }
        Creator CreateDefaultValueCallback() { return creator; }

        Value value{ nullptr };
        Creator creator{ nullptr };
        Callback callback{ nullptr };
    };
}

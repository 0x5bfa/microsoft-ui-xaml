// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "TargetPropertyPath.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    TargetPropertyPath::TargetPropertyPath(Xaml::DependencyProperty const& value) : property(value)
        {
            if (!value) throw hresult_invalid_argument();
        }

    Xaml::PropertyPath TargetPropertyPath::Path() { return path.get(); }

    void TargetPropertyPath::Path(Xaml::PropertyPath const& value) { path.set(value); property = nullptr; }

    TargetPropertyPath::Object TargetPropertyPath::Target() { return target.get(); }

    void TargetPropertyPath::Target(Object const& value) { target.set(value); }
}

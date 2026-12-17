// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Shapes.Path.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    Path::Outline Path::outline(Size, Subscriptions& changes)
    {
            return mux::runtime::geometry::snapshot(Data(), changes);
        }
}

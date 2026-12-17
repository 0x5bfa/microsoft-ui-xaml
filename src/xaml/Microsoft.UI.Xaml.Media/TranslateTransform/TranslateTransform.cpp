// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.TranslateTransform.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    TranslateTransform::Affine TranslateTransform::matrix() { return Affine::Translation(float(X()), float(Y())); }
}

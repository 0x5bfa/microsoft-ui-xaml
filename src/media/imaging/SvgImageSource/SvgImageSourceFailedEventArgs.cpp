// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Imaging.SvgImageSourceFailedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    SvgImageSourceFailedEventArgs::SvgImageSourceFailedEventArgs(Imaging::SvgImageSourceLoadStatus value) : status(value) {}

    Imaging::SvgImageSourceLoadStatus SvgImageSourceFailedEventArgs::Status() { return status; }
}

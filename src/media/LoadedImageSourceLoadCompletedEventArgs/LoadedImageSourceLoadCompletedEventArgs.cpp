// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.LoadedImageSourceLoadCompletedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    LoadedImageSourceLoadCompletedEventArgs::LoadedImageSourceLoadCompletedEventArgs(Media::LoadedImageSourceLoadStatus value) : status(value) {}

    Media::LoadedImageSourceLoadStatus LoadedImageSourceLoadCompletedEventArgs::Status() const { return status; }
}

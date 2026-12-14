// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.LoadedImageSourceLoadCompletedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct LoadedImageSourceLoadCompletedEventArgs :
        LoadedImageSourceLoadCompletedEventArgsT<LoadedImageSourceLoadCompletedEventArgs>
    {
        explicit LoadedImageSourceLoadCompletedEventArgs(Media::LoadedImageSourceLoadStatus value) : status(value) {}
        Media::LoadedImageSourceLoadStatus Status() const { return status; }

    private:
        Media::LoadedImageSourceLoadStatus status;
    };
}

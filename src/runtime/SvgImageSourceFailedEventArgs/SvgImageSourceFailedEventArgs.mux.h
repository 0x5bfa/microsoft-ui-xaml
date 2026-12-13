// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Imaging.SvgImageSourceFailedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    struct SvgImageSourceFailedEventArgs : SvgImageSourceFailedEventArgsT<SvgImageSourceFailedEventArgs>
    {
        explicit SvgImageSourceFailedEventArgs(Imaging::SvgImageSourceLoadStatus value) : status(value) {}
        Imaging::SvgImageSourceLoadStatus Status() { return status; }
        Imaging::SvgImageSourceLoadStatus status;
    };
}

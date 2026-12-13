// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Markup.XamlBinaryWriter.g.h"

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    struct XamlBinaryWriter : XamlBinaryWriterT<XamlBinaryWriter>
    {
        using Streams = winrt::Windows::Foundation::Collections::IVector<winrt::Windows::Storage::Streams::IRandomAccessStream>;
        static Markup::XamlBinaryWriterErrorInformation Write(Streams const& inputStreams, Streams const& outputStreams,
            Markup::IXamlMetadataProvider const& xamlMetadataProvider);
    };
}

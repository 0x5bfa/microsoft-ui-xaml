// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime
{
    winrt::Microsoft::Windows::ApplicationModel::Resources::IResourceManager framework_resource_manager(bool tabular);

    winrt::Microsoft::Windows::ApplicationModel::Resources::ResourceCandidate file_resource(winrt::hstring const& name);

    winrt::Microsoft::Windows::ApplicationModel::Resources::ResourceCandidate image_resource(
        winrt::Windows::Foundation::Uri const& uri);

    winrt::Windows::Foundation::IAsyncOperation<winrt::Windows::Storage::Streams::IRandomAccessStream> open_image_stream(
        winrt::Windows::Foundation::Uri uri,
        winrt::Microsoft::Windows::ApplicationModel::Resources::ResourceCandidate candidate);
}

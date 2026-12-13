// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.Media.Core.h>
#include <winrt/Windows.Media.Playback.h>
#include <appmodel.h>
#include <shlwapi.h>

#pragma comment(lib, "shlwapi.lib")

namespace mux::runtime::media
{
    // XAML exposes an IMediaPlaybackSource. The string converter creates an
    // item, preserving its track collections even for a single media file.
    inline Object playback_source(winrt::hstring const& text)
    {
        using namespace winrt::Windows;
        Foundation::Uri uri{ L"ms-appx:///", text };
        UINT32 length{};
        if (uri.SchemeName() == L"ms-appx" && GetCurrentPackageFullName(&length, nullptr) == APPMODEL_ERROR_NO_PACKAGE)
        {
            // In unpackaged apps ms-appx paths are relative to the executable.
            // Build a file URI first so that spaces, '#' and escaped path
            // segments in the application directory are handled correctly.
            std::wstring executable(32768, 0);
            auto count = GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
            if (!count || count >= executable.size()) winrt::throw_last_error();
            DWORD size = static_cast<DWORD>(count * 3 + 16);
            std::wstring base(size, 0);
            winrt::check_hresult(UrlCreateFromPathW(executable.c_str(), base.data(), &size, 0));
            std::wstring path{ uri.Path() };
            path.erase(0, path.find_first_not_of(L'/'));
            uri = Foundation::Uri(base.c_str(), path);
        }
        return Media::Playback::MediaPlaybackItem{ Media::Core::MediaSource::CreateFromUri(uri) };
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.ImageSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct ImageSource : generated::ImageSourceT<ImageSource>
    {
        using Buffer = winrt::Windows::Storage::Streams::IBuffer;
        struct Frame
        {
            uint32_t width{}, height{};
            Buffer pixels{ nullptr };
        };
        Frame const& frame() const { return current; }
        void watch(Controls::Image const& image, bool subscribe);
        winrt::event<winrt::delegate<>> frameChanged;
        // Virtual images request tiles in source pixel coordinates. Encoded images decode a whole frame.
        virtual void visible_region(winrt::Windows::Foundation::Rect const&) {}
    protected:
        static Frame allocate(int64_t width, int64_t height);
        void invalidate();
        void notify_failure(hstring const&);
        Frame current;
    private:
        std::vector<weak_ref<Controls::Image>> views;
    };
}

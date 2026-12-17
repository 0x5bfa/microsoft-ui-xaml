// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::Controls::implementation::wrap
{
    struct Alignment
    {
        float start{}, gap{};

        // Stretch distributes the excess around the cells, leaving their
        // dimensions intact. Horizontal and vertical alignments share values.
        template<class T>
        Alignment(T value, float available, float required, int64_t count)
        {
            if (!count || !std::isfinite(available)) return;
            auto extra = std::max(0.f, available - required);
            switch (static_cast<Xaml::HorizontalAlignment>(value))
            {
            case Xaml::HorizontalAlignment::Center: start = extra / 2; break;
            case Xaml::HorizontalAlignment::Right: start = extra; break;
            case Xaml::HorizontalAlignment::Stretch: gap = extra / float(count + 1); break;
            default: break;
            }
        }

        float offset(int64_t index) const { return start + gap * float(index + 1); }
        float extra(int64_t count) const { return 2 * start + gap * float(count + 1); }
    };

    inline int64_t capacity(float available, float cell, int64_t total, int32_t maximum = -1)
    {
        if (maximum > 0) total = std::min<int64_t>(maximum, total);
        if (cell > 0 && available / cell < float(total))
            return std::max<int64_t>(1, int64_t(available / cell));
        return std::max<int64_t>(1, total);
    }
}

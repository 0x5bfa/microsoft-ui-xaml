// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "StateTriggerBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct StateTriggerBase : generated::StateTriggerBaseT<StateTriggerBase>
    {
        bool active{};
        void SetActive(bool value)
        {
            tracking.check_thread();
            if (std::exchange(active, value) != value) invalidate();
        }
        void observe(Xaml::FrameworkElement const& root)
        {
            for (auto const& weak : roots) if (weak.get() == root) return;
            roots.emplace_back(root);
        }
        void changed(Property const&) override { invalidate(); }
    private:
        void invalidate()
        {
            std::erase_if(roots, [](auto const& weak) { return !weak.get(); });
            auto snapshot = roots;
            for (auto const& weak : snapshot) if (auto root = weak.get()) root.InvalidateMeasure();
        }
        std::vector<weak_ref<Xaml::FrameworkElement>> roots;
    };
}

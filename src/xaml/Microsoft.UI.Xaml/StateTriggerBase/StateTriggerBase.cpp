// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "StateTriggerBase.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    void StateTriggerBase::SetActive(bool value)
    {
            tracking.check_thread();
            if (std::exchange(active, value) != value) invalidate();
        }

    void StateTriggerBase::observe(Xaml::FrameworkElement const& root)
    {
            for (auto const& weak : roots) if (weak.get() == root) return;
            roots.emplace_back(root);
        }

    void StateTriggerBase::changed(Property const&) { invalidate(); }

    void StateTriggerBase::invalidate()
    {
            std::erase_if(roots, [](auto const& weak) { return !weak.get(); });
            auto snapshot = roots;
            for (auto const& weak : snapshot) if (auto root = weak.get()) root.InvalidateMeasure();
        }
}

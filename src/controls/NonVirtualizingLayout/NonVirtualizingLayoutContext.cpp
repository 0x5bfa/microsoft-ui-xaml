// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_CONTEXTS)
    NonVirtualizingLayoutContext::Elements NonVirtualizingLayoutContext::ChildrenCore()
    {
        if (auto host = panel.get()) return host.Children().GetView();
        auto result = single_threaded_vector<Xaml::UIElement>();
        if (auto host = repeater.get())
            if (auto source = host.ItemsSourceView())
                for (int32_t i = 0; i < source.Count(); ++i) result.Append(host.GetOrCreateElement(i));
        return result.GetView();
    }
#else
#include "Controls.NonVirtualizingLayoutContext.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    NonVirtualizingLayoutContext::Elements NonVirtualizingLayoutContext::Children() { return overridable().ChildrenCore(); }
}
#endif

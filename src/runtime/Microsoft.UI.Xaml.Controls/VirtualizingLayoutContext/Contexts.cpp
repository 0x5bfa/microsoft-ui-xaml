// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeater.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/NonVirtualizingLayoutContext/NonVirtualizingLayoutContext.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/VirtualizingLayoutContext/VirtualizingLayoutContext.mux.h"
#include "runtime/winrt/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    NonVirtualizingLayoutContext::Elements NonVirtualizingLayoutContext::ChildrenCore()
    {
        if (auto host = panel.get()) return host.Children().GetView();
        auto result = single_threaded_vector<Xaml::UIElement>();
        if (auto host = repeater.get())
            if (auto source = host.ItemsSourceView())
                for (int32_t i = 0; i < source.Count(); ++i) result.Append(host.GetOrCreateElement(i));
        return result.GetView();
    }

    int32_t VirtualizingLayoutContext::ItemCountCore()
    {
        if (auto host = panel.get()) return int32_t(host.Children().Size());
        if (auto host = repeater.get())
            if (auto source = host.ItemsSourceView()) return source.Count();
        return 0;
    }

    VirtualizingLayoutContext::Object VirtualizingLayoutContext::GetItemAtCore(int32_t index)
    {
        if (auto host = panel.get()) return host.Children().GetAt(index);
        if (auto host = repeater.get())
            if (auto source = host.ItemsSourceView()) return source.GetAt(index);
        throw hresult_out_of_bounds();
    }

    Xaml::UIElement VirtualizingLayoutContext::GetOrCreateElementAtCore(int32_t index, Options options)
    {
        if (auto host = panel.get()) return host.Children().GetAt(index);
        auto host = repeater.get();
        if (!host) throw hresult_illegal_method_call();
        return get_self<ItemsRepeater>(host)->realize(index, options);
    }

    void VirtualizingLayoutContext::RecycleElementCore(Xaml::UIElement const& value)
    {
        if (auto host = repeater.get()) get_self<ItemsRepeater>(host)->recycle(value);
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Controls/RepeaterTestHooks/RepeaterTestHooks.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Layout/Layout.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    hstring RepeaterTestHooks::GetLayoutId(Object const& value)
    {
        if (auto layout = value.try_as<Xaml::Controls::Layout>())
            return get_self<Xaml::Controls::implementation::Layout>(layout)->LayoutId();
        return {};
    }

    void RepeaterTestHooks::SetLayoutId(Object const& value, hstring const& id)
    {
        if (auto layout = value.try_as<Xaml::Controls::Layout>())
            get_self<Xaml::Controls::implementation::Layout>(layout)->LayoutId(id);
    }

    int32_t RepeaterTestHooks::GetElementFactoryElementIndex() { return factoryIndex; }
    void RepeaterTestHooks::SetElementFactoryElementIndex(int32_t value) { factoryIndex = value; }
    int32_t RepeaterTestHooks::GetLogItemIndex() { return logItemIndex; }
    void RepeaterTestHooks::SetLogItemIndex(int32_t value) { logItemIndex = value; }

    event_token RepeaterTestHooks::BuildTreeCompleted(BuildTreeCompletedHandler const& value) { return onBuildTreeCompleted.add(value); }

    void RepeaterTestHooks::BuildTreeCompleted(event_token const& token) noexcept { onBuildTreeCompleted.remove(token); }

    void RepeaterTestHooks::notify() { onBuildTreeCompleted(nullptr, nullptr); }
}

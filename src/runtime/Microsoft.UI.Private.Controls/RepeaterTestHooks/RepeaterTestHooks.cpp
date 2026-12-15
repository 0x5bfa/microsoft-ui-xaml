// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Private.Controls/RepeaterTestHooks/RepeaterTestHooks.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Layout/Layout.mux.h"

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
}

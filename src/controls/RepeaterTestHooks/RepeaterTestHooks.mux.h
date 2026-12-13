// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.RepeaterTestHooks.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct RepeaterTestHooks : RepeaterTestHooksT<RepeaterTestHooks>
    {
        using Object = winrt::Windows::Foundation::IInspectable;
        using BuildTreeCompletedHandler = winrt::Windows::Foundation::TypedEventHandler<Object, Object>;
        inline static event<BuildTreeCompletedHandler> onBuildTreeCompleted;
        static event_token BuildTreeCompleted(BuildTreeCompletedHandler const& value) { return onBuildTreeCompleted.add(value); }
        static void BuildTreeCompleted(event_token const& token) noexcept { onBuildTreeCompleted.remove(token); }
        static hstring GetLayoutId(Object const& layout);
        static void SetLayoutId(Object const& layout, hstring const& id);
        static int32_t GetElementFactoryElementIndex();
        static void SetElementFactoryElementIndex(int32_t index);
        static int32_t GetLogItemIndex();
        static void SetLogItemIndex(int32_t logItemIndex);
        static void notify() { onBuildTreeCompleted(nullptr, nullptr); }
    private:
        inline static thread_local int32_t factoryIndex{};
        inline static thread_local int32_t logItemIndex{ -1 };
    };
}

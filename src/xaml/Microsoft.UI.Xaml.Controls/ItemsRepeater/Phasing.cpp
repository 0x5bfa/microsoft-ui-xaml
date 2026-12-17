// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeater.h"
#include "xaml/Microsoft.UI.Private.Controls/RepeaterTestHooks/RepeaterTestHooks.h"
#include "xaml/Microsoft.UI.Xaml.Markup/XamlBindingHelper/XamlBindingHelper.h"
#include <deque>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        Markup::IDataTemplateComponent template_component(Xaml::UIElement const& element)
        {
            // Compiled templates attach the bindings to the template root.
            // A custom factory may supply a root implementing the interface itself.
            auto attached = Markup::implementation::XamlBindingHelper::GetDataTemplateComponent(element);
            return attached ? attached : element.try_as<Markup::IDataTemplateComponent>();
        }

        struct BuildQueue
        {
            std::deque<std::function<bool()>> pending;
            event_token rendering{};

            void enqueue(std::function<bool()> work)
            {
                if (!rendering)
                    rendering = Media::CompositionTarget::Rendering([this](auto const&, auto const&) { run(); });
                pending.push_back(std::move(work));
            }

            void run()
            {
                auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(40);
                while (!pending.empty() && std::chrono::steady_clock::now() < deadline)
                {
                    auto work = std::move(pending.front());
                    pending.pop_front();
                    if (work()) pending.push_back(std::move(work));
                }
                if (pending.empty())
                {
                    Media::CompositionTarget::Rendering(std::exchange(rendering, event_token{}));
                    UI::Private::Controls::implementation::RepeaterTestHooks::notify();
                }
            }
        };
        thread_local BuildQueue scheduler;
    }

#define WINUI_XAML_FROM_PHASING
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeater.cpp"
#undef WINUI_XAML_FROM_PHASING
}

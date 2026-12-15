// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeater.mux.h"
#include "runtime/Microsoft.UI.Private.Controls/RepeaterTestHooks/RepeaterTestHooks.mux.h"
#include "runtime/Microsoft.UI.Xaml.Markup/XamlBindingHelper/XamlBindingHelper.mux.h"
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

    void ItemsRepeater::bind_template(Visual const& child, Object const& data, int32_t index)
    {
        auto component = template_component(child);
        if (!component) return;
        component.Recycle();
        int32_t next = -1;
        component.ProcessBindings(data, index, 0, next);
        if (next <= 0 || template_component(child) != component) return;

        for (auto& entry : entries)
        {
            if (entry->element.get() != child || entry->binding) continue;
            auto binding = std::make_unique<Binding>(tracking);
            binding->component.set(component);
            binding->data.set(data);
            binding->phase = next;
            entry->binding = std::move(binding);
            if (!phasePending)
            {
                scheduler.enqueue([weak = get_weak()]
                {
                    if (auto owner = weak.get()) return owner->process_phase();
                    return false;
                });
                phasePending = true;
            }
            break;
        }
    }

    bool ItemsRepeater::process_phase()
    {
        Rect window{ 0, 0, INFINITY, INFINITY };
        if (auto typed = context.get().try_as<Controls::VirtualizingLayoutContext>())
        {
            window = typed.VisibleRect();
            auto origin = typed.LayoutOrigin();
            window.X -= origin.X;
            window.Y -= origin.Y;
        }

        Entry* selected{};
        std::pair<bool, int32_t> priority;
        for (auto const& entry : entries)
        {
            if (!entry->binding) continue;
            auto bounds = node(entry->element.get()).layoutSlot;
            bool outsideWindow = bounds.X + bounds.Width < window.X || bounds.Y + bounds.Height < window.Y ||
                bounds.X > window.X + window.Width || bounds.Y > window.Y + window.Height;
            std::pair candidate{ outsideWindow, entry->binding->phase };
            if (!selected || candidate < priority)
            {
                priority = candidate;
                selected = entry.get();
            }
        }
        if (!selected)
        {
            phasePending = false;
            return false;
        }

        // ProcessBindings can synchronously recycle the element or replace the source.
        auto child = selected->element.get();
        auto binding = std::move(selected->binding);
        auto component = binding->component.get();
        if (template_component(child) != component) return true;
        int32_t next = -1;
        component.ProcessBindings(binding->data.get(), -1, binding->phase, next);
        if (next > 0 && next <= binding->phase)
            throw hresult_error(E_FAIL, L"Phases are required to be monotonically increasing.");
        for (auto& entry : entries)
        {
            if (entry.get() != selected || entry->element.get() != child || entry->binding) continue;
            if (next > 0)
            {
                binding->phase = next;
                entry->binding = std::move(binding);
            }
            child.Measure(node(child).availableSize);
            break;
        }
        return true;
    }
}

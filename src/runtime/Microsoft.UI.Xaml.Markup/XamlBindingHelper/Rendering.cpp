// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "Rendering.h"

namespace mux::runtime::markup
{
    namespace
    {
        using Element = xaml::implementation::UIElement;

        // x:Phase affects drawing alone. Keep the layout, hit testing and all
        // property values intact, including a recycled Image's Source.
        thread_local std::map<Element*, winrt::weak_ref<xaml::UIElement>> suspended;
        thread_local size_t untilSweep{ 64 };
    }

    bool rendering_suspended(Element& element)
    {
        auto found = suspended.find(&element);
        if (found == suspended.end()) return false;
        if (found->second.get()) return true;
        // The allocator reused an address after a template was discarded.
        suspended.erase(found);
        return false;
    }

    void suspend_rendering(xaml::UIElement const& target, bool suspend)
    {
        if (!target) throw winrt::hresult_invalid_argument();
        auto& element = Element::node(target);
        element.tracking.check_thread();
        if (suspend == rendering_suspended(element)) return;
        if (suspend)
        {
            // A discarded template may never get a matching ResumeRendering.
            if (--untilSweep == 0)
            {
                std::erase_if(suspended, [](auto const& entry) { return !entry.second.get(); });
                untilSweep = std::max<size_t>(64, suspended.size());
            }
            suspended.emplace(&element, winrt::make_weak(target));
        }
        else suspended.erase(&element);
        if (auto host = element.host()) host->invalidate();
    }
}

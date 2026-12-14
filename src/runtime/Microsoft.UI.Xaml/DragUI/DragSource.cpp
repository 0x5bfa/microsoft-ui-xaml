// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/DragUI/DragConnection.h"
#include "runtime/Microsoft.UI.Xaml/DragUI/DragUI.mux.h"
#include "runtime/Microsoft.UI.Xaml/DragStartingEventArgs/DragStartingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/DropCompletedEventArgs/DropCompletedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    namespace drag = mux::runtime::drag;
    using Operation = drag::Result;

    drag::Operation UIElement::StartDragAsync(UI::Input::PointerPoint point)
    {
        tracking.check_thread();
        if (!point) throw hresult_invalid_argument();
        auto element = self();
        auto root = XamlRoot();
        if (!root || !root.ContentIsland()) throw hresult_illegal_method_call();
        auto manager = drag::platform::DragDropManager::GetForIsland(root.ContentIsland());
        drag::platform::DragOperation operation;
        auto data = make_self<DragStartingEventArgs>();
        data->original.set(element);
        data->position = point.Position();
        data->data.set(operation.Data());
        auto visual = make_self<DragUI>();
        visual->content = operation;
        data->visual.set(visual.as<Xaml::DragUI>());
        using Start = winrt::Windows::Foundation::TypedEventHandler<Visual, Xaml::DragStartingEventArgs>;
        raise<Start>(L"Microsoft.UI.Xaml.UIElement.DragStarting", element, data.as<Xaml::DragStartingEventArgs>());
        co_await data->pending->finish();
        if (data->Cancel() || element.XamlRoot() != root) co_return Operation::None;

        operation.AllowedOperations(data->allowed);
        auto cancellation = co_await get_cancellation_token();
        cancellation.enable_propagation();
        Operation result{};
        try { result = co_await operation.StartAsync(manager, point); }
        catch (hresult_canceled const&) { result = Operation::None; }
        auto completed = make_self<DropCompletedEventArgs>();
        completed->original.set(element);
        completed->result = result;
        using Done = winrt::Windows::Foundation::TypedEventHandler<Visual, Xaml::DropCompletedEventArgs>;
        raise<Done>(L"Microsoft.UI.Xaml.UIElement.DropCompleted", element, completed.as<Xaml::DropCompletedEventArgs>());
        co_return result;
    }
}

namespace mux::runtime::drag
{
    void automatic(Visual target, input::PointerPoint const& point)
    {
        for (auto const& item : route(target))
        {
            if (!item.CanDrag()) continue;
            if (!item.XamlRoot() || !item.XamlRoot().ContentIsland()) return;
            auto result = item.StartDragAsync(point);
            result.Completed([](auto&&, auto&&) {});
            return;
        }
    }
}

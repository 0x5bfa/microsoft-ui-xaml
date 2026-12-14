// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/Bubbling.h"
#include "runtime/Microsoft.UI.Xaml/BringIntoViewRequestedEventArgs/BringIntoViewRequestedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using Request = Xaml::BringIntoViewRequestedEventArgs;

    void UIElement::StartBringIntoView() { StartBringIntoView(nullptr); }

    void UIElement::StartBringIntoView(Xaml::BringIntoViewOptions const& options)
    {
        tracking.check_thread();
        if (!XamlRoot()) return;
        auto data = make_self<BringIntoViewRequestedEventArgs>();
        data->original.set(self());
        data->target.set(self());
        auto region = options ? options.TargetRect() : nullptr;
        if (options)
        {
            data->horizontal = options.HorizontalAlignmentRatio();
            data->vertical = options.VerticalAlignmentRatio();
            data->x = options.HorizontalOffset();
            data->y = options.VerticalOffset();
            data->animate = options.AnimationDesired();
        }
        auto dispatch = [target = make_weak(self()), expected = make_weak(XamlRoot()), args = data.as<Request>(), region]
        {
            auto source = target.get();
            if (!source || !source.XamlRoot() || source.XamlRoot() != expected.get()) return;
            auto size = source.RenderSize();
            args.TargetRect(region ? region.Value() : Rect{ 0, 0, size.Width, size.Height });
            using Handler = winrt::Windows::Foundation::TypedEventHandler<Visual, Request>;
            mux::runtime::bubble(source, [&](UIElement& item)
            {
                if (!args.Handled()) item.overridable().OnBringIntoViewRequested(args);
                item.raise<Handler>(L"Microsoft.UI.Xaml.UIElement.BringIntoViewRequested", item.self(), args);
            });
        };
        if (auto queue = DispatcherQueue(); !queue || !queue.TryEnqueue(dispatch)) dispatch();
    }
}

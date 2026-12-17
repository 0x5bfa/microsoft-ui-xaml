// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/InkCanvasAutomationPeer/InkCanvasAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    // The native provider converts root DIPs to physical screen coordinates once.
    InkCanvasAutomationPeer::Rect InkCanvasAutomationPeer::GetBoundingRectangleCore()
    {
        using Node = Xaml::implementation::UIElement;
        auto element = Owner();
        if (!element || !element.XamlRoot()) return {};
        auto bounds = Node::node(element).absolute();
        auto intersect = [&](Rect const& clip)
        {
            auto right = std::min(bounds.X + bounds.Width, clip.X + clip.Width);
            auto bottom = std::min(bounds.Y + bounds.Height, clip.Y + clip.Height);
            bounds.X = std::max(bounds.X, clip.X);
            bounds.Y = std::max(bounds.Y, clip.Y);
            bounds.Width = right - bounds.X;
            bounds.Height = bottom - bounds.Y;
        };
        auto size = element.XamlRoot().Size();
        intersect({ 0, 0, size.Width, size.Height });
        for (auto current = element; current; current = Node::node(current).visual_parent())
        {
            if (current.Visibility() != Xaml::Visibility::Visible) return {};
            auto& node = Node::node(current);
            if (auto clip = node.local_clip())
                intersect(current.TransformToVisual(nullptr).TransformBounds(*clip));
            if (current.try_as<Controls::ScrollContentPresenter>() || current.try_as<Controls::Primitives::ScrollPresenter>())
                intersect(node.absolute());
            if (bounds.Width <= 0 || bounds.Height <= 0) return {};
        }
        return bounds;
    }

    bool InkCanvasAutomationPeer::IsOffscreenCore()
    {
        auto bounds = GetBoundingRectangleCore();
        return bounds.Width <= 0 || bounds.Height <= 0;
    }

    InkCanvasAutomationPeer::InkCanvasAutomationPeer(Controls::InkCanvas const& value) { owner = value; }

    hstring InkCanvasAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::InkCanvas>()); }

    InkCanvasAutomationPeer::Type InkCanvasAutomationPeer::GetAutomationControlTypeCore() { return Type::Pane; }
}

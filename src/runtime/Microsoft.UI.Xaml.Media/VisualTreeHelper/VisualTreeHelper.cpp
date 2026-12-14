// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media/VisualTreeHelper/VisualTreeHelper.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/FocusManager/FocusManager.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml.Shapes/Shape/Shape.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.mux.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    using Tree = VisualTreeHelper;
    using Node = Xaml::implementation::UIElement;
    using Visual = Xaml::UIElement;
    using Visuals = mux::runtime::Visuals;
    using Focus = Input::implementation::FocusManager;

    static Visuals children(Xaml::DependencyObject const& reference)
    {
        if (!reference) throw hresult_invalid_argument();
        auto element = reference.try_as<Visual>();
        return element ? Node::node(element).children() : Visuals{};
    }

    Xaml::DependencyObject Tree::GetChild(Xaml::DependencyObject const& reference, int32_t index)
    {
        auto list = children(reference);
        if (index < 0 || size_t(index) >= list.size()) throw hresult_out_of_bounds();
        return list[index];
    }

    int32_t Tree::GetChildrenCount(Xaml::DependencyObject const& reference)
    {
        return int32_t(children(reference).size());
    }

    Xaml::DependencyObject Tree::GetParent(Xaml::DependencyObject const& reference)
    {
        if (!reference) throw hresult_invalid_argument();
        auto element = reference.try_as<Visual>();
        return element ? Node::node(element).visual_parent() : nullptr;
    }

    void Tree::DisconnectChildrenRecursive(Visual const& element)
    {
        if (!element) throw hresult_invalid_argument();
        auto& item = Node::node(element);
        item.disconnect_visual_children();
        for (auto const& child : item.children()) DisconnectChildrenRecursive(child);
    }

    Tree::Popups Tree::GetOpenPopupsForXamlRoot(Xaml::XamlRoot const& root)
    {
        std::vector<Controls::Primitives::Popup> results;
        if (root)
        {
            auto& popups = get_self<Xaml::implementation::XamlRoot>(root)->popups;
            for (auto it = popups.rbegin(); it != popups.rend(); ++it)
                if (auto popup = it->get(); popup && popup.IsOpen()) results.push_back(popup);
        }
        return single_threaded_vector(std::move(results)).GetView();
    }

    Tree::Popups Tree::GetOpenPopups(Xaml::Window const& window)
    {
        if (!window) return GetOpenPopupsForXamlRoot(Focus::active_root());
        auto content = window.Content();
        return GetOpenPopupsForXamlRoot(content ? content.XamlRoot() : nullptr);
    }

    static bool hits(Visual const& visual, Tree::Rect const& query, bool all, Visuals& results)
    {
        auto& item = Node::node(visual);
        if (item.Visibility() != Xaml::Visibility::Visible || (!all && (!item.IsHitTestVisible() || !item.enabled())))
            return false;
        auto inverse = item.world_transform();
        if (!inverse.Invert()) return false;
        auto area = inverse.TransformPoint({ query.X, query.Y });
        float x = area.x, y = area.y, right = x, bottom = y;
        if (query.Width || query.Height)
        {
            for (auto dx : { 0.f, query.Width })
                for (auto dy : { 0.f, query.Height })
                {
                    auto p = inverse.TransformPoint({ query.X + dx, query.Y + dy });
                    x = std::min(x, p.x); right = std::max(right, p.x);
                    y = std::min(y, p.y); bottom = std::max(bottom, p.y);
                }
        }
        auto intersects = [&](Tree::Rect r)
        {
            return right >= r.X && bottom >= r.Y && x < r.X + r.Width && y < r.Y + r.Height;
        };
        if (auto clip = item.local_clip(); clip && !intersects(*clip)) return false;
        bool hit = intersects({ 0, 0, item.bounds.Width, item.bounds.Height });
        if (hit && !query.Width && !query.Height)
            if (auto shape = visual.try_as<Shapes::Shape>())
                hit = get_self<Shapes::implementation::Shape>(shape)->contains(x, y);
        auto list = item.stacking_order();
        for (auto it = list.rbegin(); it != list.rend(); ++it)
            if (hits(*it, query, all, results)) hit = true;
        if (hit) results.push_back(visual);
        return hit;
    }

    Tree::Elements Tree::FindElementsInHostCoordinates(Rect const& rect, Visual const& subtree, bool all)
    {
        Visuals results;
        if (subtree) hits(subtree, rect, all, results);
        else if (auto root = Focus::active_root())
        {
            for (auto const& popup : GetOpenPopupsForXamlRoot(root))
                if (auto child = popup.Child()) hits(child, rect, all, results);
            if (auto content = root.Content()) hits(content, rect, all, results);
        }
        return single_threaded_vector(std::move(results));
    }

    Tree::Elements Tree::FindElementsInHostCoordinates(Point const& point, Visual const& subtree, bool all)
    {
        return FindElementsInHostCoordinates(Rect{ point.X, point.Y, 0, 0 }, subtree, all);
    }
}

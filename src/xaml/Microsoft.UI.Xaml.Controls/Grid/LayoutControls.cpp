// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Grid/ColumnDefinitionCollection.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Grid/RowDefinitionCollection.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Grid/ColumnDefinition.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentPresenter/ContentPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Grid/Grid.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Panel/Panel.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Grid/RowDefinition.h"
#include "xaml/Microsoft.UI.Xaml.Controls/UIElementCollection/UIElementCollection.h"
#include "xaml/Microsoft.UI.Xaml.Controls/UIElementCollection/PanelChildren.h"
#include "xaml/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"
#include "xaml/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    static Xaml::Thickness add(Xaml::Thickness a, Xaml::Thickness b)
    {
        return { a.Left + b.Left, a.Top + b.Top, a.Right + b.Right, a.Bottom + b.Bottom };
    }

#define WINUI_XAML_LAYOUTCONTROLS_1
#include "xaml/Microsoft.UI.Xaml.Controls/Grid/Grid.cpp"
#undef WINUI_XAML_LAYOUTCONTROLS_1
#define WINUI_XAML_LAYOUTCONTROLS_1
#include "xaml/Microsoft.UI.Xaml.Controls/ContentPresenter/ContentPresenter.cpp"
#undef WINUI_XAML_LAYOUTCONTROLS_1
#define WINUI_XAML_LAYOUTCONTROLS_1
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.cpp"
#undef WINUI_XAML_LAYOUTCONTROLS_1

#define WINUI_XAML_LAYOUTCONTROLS_2
#include "xaml/Microsoft.UI.Xaml.Controls/ContentPresenter/ContentPresenter.cpp"
#undef WINUI_XAML_LAYOUTCONTROLS_2
#define WINUI_XAML_LAYOUTCONTROLS_2
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.cpp"
#undef WINUI_XAML_LAYOUTCONTROLS_2
#define WINUI_XAML_LAYOUTCONTROLS_1
#include "xaml/Microsoft.UI.Xaml.Controls/Panel/Panel.cpp"
#undef WINUI_XAML_LAYOUTCONTROLS_1

    Controls::UIElementCollection panel_children(Xaml::implementation::UIElement& owner,
        tracker_ref<Controls::UIElementCollection>& collection)
    {
        if (auto value = collection.get()) return value;
        auto list = make_self<UIElementCollection>();
        list->validate = [weak = owner.get_weak()](Visuals const& old, Visuals const& next)
        {
            auto pin = weak.get();
            if (!pin) throw hresult_error(RO_E_CLOSED);
            std::set<Visual> seen;
            for (auto& child : next)
            {
                if (!seen.insert(child).second) throw hresult_invalid_argument();
                if (std::find(old.begin(), old.end(), child) == old.end()) pin->validate_child(child);
            }
        };
        list->changed = [weak = owner.get_weak()](Visuals const& old, Visuals const& next)
        {
            if (auto pin = weak.get())
            {
                for (auto& child : old)
                    if (std::find(next.begin(), next.end(), child) == next.end()) pin->orphan(child);
                for (auto& child : next)
                    if (std::find(old.begin(), old.end(), child) == old.end()) pin->adopt(child);
                pin->InvalidateMeasure();
            }
        };
        collection.set(list.as<Controls::UIElementCollection>());
        return collection.get();
    }

    Visuals panel_snapshot(tracker_ref<Controls::UIElementCollection> const& collection)
    {
        auto value = collection.get();
        return value ? get_self<UIElementCollection>(value)->snapshot() : Visuals{};
    }

#define WINUI_XAML_LAYOUTCONTROLS_2
#include "xaml/Microsoft.UI.Xaml.Controls/Panel/Panel.cpp"
#undef WINUI_XAML_LAYOUTCONTROLS_2

    template<class List, class Definition, class T>
    static T definitions(tracker_ref<T>& storage, weak_ref<Grid> weak)
    {
        if (auto value = storage.get()) return value;
        auto list = make_self<List>();
        list->changed = [weak](auto const& old, auto const& next)
        {
            auto invalidate = [weak] { if (auto pin = weak.get()) pin->InvalidateMeasure(); };
            for (auto& value : old) get_self<Definition>(value)->invalidate = {};
            for (auto& value : next) get_self<Definition>(value)->invalidate = invalidate;
            invalidate();
        };
        storage.set(list.template as<T>());
        return storage.get();
    }

#define WINUI_XAML_LAYOUTCONTROLS_2
#include "xaml/Microsoft.UI.Xaml.Controls/Grid/Grid.cpp"
#undef WINUI_XAML_LAYOUTCONTROLS_2

#define WINUI_XAML_LAYOUTCONTROLS
#include "xaml/Microsoft.UI.Xaml.Controls/Grid/RowDefinition.cpp"
#undef WINUI_XAML_LAYOUTCONTROLS
#define WINUI_XAML_LAYOUTCONTROLS
#include "xaml/Microsoft.UI.Xaml.Controls/Grid/ColumnDefinition.cpp"
#undef WINUI_XAML_LAYOUTCONTROLS

    struct Track
    {
        GridLength length{ 1, GridUnitType::Star };
        double min{}, max{ INFINITY }, size{};
        bool star() const { return length.GridUnitType == GridUnitType::Star; }
    };

    struct Axis
    {
        double gap;
        std::vector<Track> tracks;
        void reset()
        {
            if (tracks.empty()) tracks.emplace_back();
            for (auto& t : tracks)
            {
                t.max = std::max(t.min, t.max);
                t.size = t.length.GridUnitType == GridUnitType::Pixel ?
                    std::clamp(t.length.Value, t.min, t.max) : t.min;
            }
        }
        double extent(int first, int count) const
        {
            double value = gap * std::max(count - 1, 0);
            for (int i = first; i < first + count; ++i) value += tracks[i].size;
            return value;
        }
        double total() const { return extent(0, int(tracks.size())); }
        void distribute(double space)
        {
            if (!std::isfinite(space)) return;
            double weight{};
            for (auto& t : tracks) if (t.star()) weight += t.length.Value;
            auto extra = std::max(0., space - total());
            for (auto& t : tracks) if (t.star() && weight > 0)
                t.size = std::min(t.max, t.size + extra * t.length.Value / weight);
        }
        void require(int first, int span, double desired, bool autoOnly)
        {
            auto extra = desired - extent(first, span);
            for (int i = first; extra > 0 && i < first + span; ++i)
            {
                auto& t = tracks[i];
                if (t.length.GridUnitType != GridUnitType::Auto && !(t.star() && !autoOnly)) continue;
                double delta = std::min(extra, t.max - t.size);
                extra -= delta;
                t.size += delta;
            }
        }
    };

#define WINUI_XAML_LAYOUTCONTROLS_3
#include "xaml/Microsoft.UI.Xaml.Controls/Grid/Grid.cpp"
#undef WINUI_XAML_LAYOUTCONTROLS_3
}

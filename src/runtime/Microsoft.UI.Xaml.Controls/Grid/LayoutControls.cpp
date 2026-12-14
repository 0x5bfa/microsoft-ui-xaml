// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ColumnDefinitionCollection/ColumnDefinitionCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RowDefinitionCollection/RowDefinitionCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Border/Border.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ColumnDefinition/ColumnDefinition.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentPresenter/ContentPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Grid/Grid.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Panel/Panel.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RowDefinition/RowDefinition.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/UIElementCollection/UIElementCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/UIElementCollection/PanelChildren.h"
#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"
#include "runtime/winrt/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    static Xaml::Thickness add(Xaml::Thickness a, Xaml::Thickness b)
    {
        return { a.Left + b.Left, a.Top + b.Top, a.Right + b.Right, a.Bottom + b.Bottom };
    }

    Xaml::Thickness Border::inset() { return add(Padding(), BorderThickness()); }
    Xaml::Thickness Grid::inset() { return add(Padding(), BorderThickness()); }
    Xaml::Thickness ContentPresenter::inset() { return add(Padding(), BorderThickness()); }
    Xaml::Thickness Control::inset() { return Template() ? Xaml::Thickness{} : add(Padding(), BorderThickness()); }

    void Border::Child(Visual const& value)
    {
        auto old = Child();
        if (old == value) return;
        if (value) validate_child(value);
        child.set(value);
        if (old) orphan(old);
        if (value) adopt(value);
    }

    void Border::paint(Surface& dst, Rect const& r, double alpha)
    {
        dst.box(r, Background(), BorderBrush(), BorderThickness(), alpha, CornerRadius(), BackgroundSizing());
    }
    void ContentPresenter::paint(Surface& dst, Rect const& r, double alpha)
    {
        dst.box(r, Background(), BorderBrush(), BorderThickness(), alpha, CornerRadius(), BackgroundSizing());
    }
    void Control::paint(Surface& dst, Rect const& r, double alpha)
    {
        if (!Template()) dst.box(r, Background(), BorderBrush(), BorderThickness(), alpha, CornerRadius(), BackgroundSizing());
    }
    void Panel::paint(Surface& dst, Rect const& r, double alpha)
    {
        dst.box(r, Background(), BorderBrushProtected(), BorderThicknessProtected(), alpha, CornerRadiusProtected(), sizing());
    }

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

    Controls::UIElementCollection Panel::Children() { return panel_children(*this, collection); }
    Visuals Panel::children() { return panel_snapshot(collection); }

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

    Controls::RowDefinitionCollection Grid::RowDefinitions()
    {
        return definitions<RowDefinitionCollection, RowDefinition>(rows, get_weak());
    }
    Controls::ColumnDefinitionCollection Grid::ColumnDefinitions()
    {
        return definitions<ColumnDefinitionCollection, ColumnDefinition>(columns, get_weak());
    }

    Object RowDefinition::initial(Property const& key)
    {
        if (&key == &HeightDescriptor) return box_value(GridLength{ 1, GridUnitType::Star });
        if (&key == &MaxHeightDescriptor) return box_value(double(INFINITY));
        return DependencyObject::initial(key);
    }
    Object ColumnDefinition::initial(Property const& key)
    {
        if (&key == &WidthDescriptor) return box_value(GridLength{ 1, GridUnitType::Star });
        if (&key == &MaxWidthDescriptor) return box_value(double(INFINITY));
        return DependencyObject::initial(key);
    }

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

    Size Grid::layout(Size available, bool arrange)
    {
        Axis x{ ColumnSpacing() }, y{ RowSpacing() };
        if (columns.get()) for (auto const& c : columns.get()) x.tracks.push_back({ c.Width(), c.MinWidth(), c.MaxWidth() });
        if (rows.get()) for (auto const& r : rows.get()) y.tracks.push_back({ r.Height(), r.MinHeight(), r.MaxHeight() });
        x.reset();
        y.reset();
        auto pad = inset();
        auto width = available.Width - pad.Left - pad.Right, height = available.Height - pad.Top - pad.Bottom;
        struct Cell { Visual child; int col, row, cols, rows; };
        std::vector<Cell> cells;
        for (auto& child : children())
        {
            auto fe = child.try_as<Xaml::FrameworkElement>();
            int col = fe ? std::clamp(GetColumn(fe), 0, int(x.tracks.size()) - 1) : 0;
            int row = fe ? std::clamp(GetRow(fe), 0, int(y.tracks.size()) - 1) : 0;
            int cs = fe ? std::clamp(GetColumnSpan(fe), 1, int(x.tracks.size()) - col) : 1;
            int rs = fe ? std::clamp(GetRowSpan(fe), 1, int(y.tracks.size()) - row) : 1;
            cells.push_back({ child, col, row, cs, rs });
            if (!arrange) child.Measure({ float(std::max(0., width)), float(std::max(0., height)) });
            x.require(col, cs, child.DesiredSize().Width, arrange);
            y.require(row, rs, child.DesiredSize().Height, arrange);
        }
        if (!arrange) return { float(x.total() + pad.Left + pad.Right), float(y.total() + pad.Top + pad.Bottom) };
        x.distribute(width);
        y.distribute(height);
        for (uint32_t i = 0; columns.get() && i < columns.get().Size(); ++i)
            get_self<ColumnDefinition>(columns.get().GetAt(i))->actual = x.tracks[i].size;
        for (uint32_t i = 0; rows.get() && i < rows.get().Size(); ++i)
            get_self<RowDefinition>(rows.get().GetAt(i))->actual = y.tracks[i].size;
        for (auto& c : cells)
            c.child.Arrange({ float(pad.Left + x.extent(0, c.col) + (c.col ? x.gap : 0)),
                float(pad.Top + y.extent(0, c.row) + (c.row ? y.gap : 0)),
                float(x.extent(c.col, c.cols)), float(y.extent(c.row, c.rows)) });
        return available;
    }

    Size Grid::MeasureOverride(Size const& size) { return layout(size, false); }
    Size Grid::ArrangeOverride(Size const& size) { return layout(size, true); }
}

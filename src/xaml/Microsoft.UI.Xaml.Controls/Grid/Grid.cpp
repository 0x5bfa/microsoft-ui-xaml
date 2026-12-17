// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LAYOUTCONTROLS_1)
    Xaml::Thickness Grid::inset() { return add(Padding(), BorderThickness()); }
#elif defined(WINUI_XAML_LAYOUTCONTROLS_2)
    Controls::RowDefinitionCollection Grid::RowDefinitions()
    {
        return definitions<RowDefinitionCollection, RowDefinition>(rows, get_weak());
    }
    Controls::ColumnDefinitionCollection Grid::ColumnDefinitions()
    {
        return definitions<ColumnDefinitionCollection, ColumnDefinition>(columns, get_weak());
    }
#elif defined(WINUI_XAML_LAYOUTCONTROLS_3)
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
#else
#include "Controls.Grid.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    int32_t Grid::DefaultRowSpan() { return 1; }

    int32_t Grid::DefaultColumnSpan() { return 1; }

    Controls::BackgroundSizing Grid::sizing() { return BackgroundSizing(); }

    Media::Brush Grid::BorderBrushProtected() { return BorderBrush(); }

    void Grid::BorderBrushProtected(Media::Brush const& value) { BorderBrush(value); }

    Xaml::Thickness Grid::BorderThicknessProtected() { return BorderThickness(); }

    void Grid::BorderThicknessProtected(Xaml::Thickness const& value) { BorderThickness(value); }

    Xaml::CornerRadius Grid::CornerRadiusProtected() { return CornerRadius(); }

    void Grid::CornerRadiusProtected(Xaml::CornerRadius const& value) { CornerRadius(value); }
}
#endif

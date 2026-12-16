// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

    controls::Grid load_grid_fixture(std::string_view name)
    {
        auto path = "fixtures/grid/" + std::string(name) + ".xaml";
        return load_fixture(path.c_str()).as<controls::Grid>();
    }

    void verify_grid_square(ui::FrameworkElement const& element, double expected, double tolerance = 0.0001)
    {
        CHECK(expected - element.ActualWidth() < tolerance);
        CHECK(expected - element.ActualHeight() < tolerance);
    }

    void verify_grid_argument_error(auto const& action)
    {
        try
        {
            action();
        }
        catch (hresult_error const& error)
        {
            CHECK(error.code() == E_INVALIDARG);
            return;
        }
        CHECK(false);
    }

    void grid_definition_limit(std::string_view name, double expected)
    {
        auto grid = load_grid_fixture(name);
        Host host({ 400, 400 });
        host.content(grid);
        host.render();
        CHECK(grid.DesiredSize().Width == expected && grid.DesiredSize().Height == expected);
    }

    void grid_layout_tests(auto const& run)
    {
        using controls::Grid;
        using ui::GridLengthHelper;
        using ui::GridUnitType;
        using ui::Shapes::Rectangle;

        run(L"grid-definition-minimum", [] { grid_definition_limit("VerifyMinWidthAndMinHeight", 100); });
        run(L"grid-row-and-column-lengths", []
        {
            auto grid = load_grid_fixture("VerifyGridLengthForRowsAndColumns");
            Host host({ 400, 400 });
            host.content(grid);
            host.render();
            constexpr double expected[]{ 25, 50, 75, 75, 25 };
            CHECK(grid.ColumnDefinitions().Size() == 5 && grid.RowDefinitions().Size() == 5);
            for (uint32_t index = 0; index < 5; ++index)
            {
                CHECK(grid.RowDefinitions().GetAt(index).ActualHeight() == expected[index]);
                CHECK(grid.ColumnDefinitions().GetAt(index).ActualWidth() == expected[index]);
            }
        });
        run(L"grid-pixel-priority", []
        {
            auto grid = load_grid_fixture("VerifyPixelTakesPriorityOverStar");
            grid.Width(30);
            grid.Height(30);
            Rectangle child;
            grid.Children().Append(child);
            Host host({ 400, 400 });
            host.content(grid);
            host.render();
            CHECK(child.ActualWidth() == 10 && child.ActualHeight() == 10);
        });
        run(L"grid-auto-priority", []
        {
            auto grid = load_grid_fixture("VerifyAutoTakesPriorityOverStar");
            grid.Width(45);
            grid.Height(45);
            Rectangle child;
            grid.Children().Append(child);
            Host host({ 400, 400 });
            host.content(grid);
            host.render();
            verify_grid_square(child, 15);
        });
        run(L"grid-negative-pixel-size", []
        {
            verify_grid_argument_error([] { GridLengthHelper::FromPixels(-1); });
            verify_grid_argument_error([] { GridLengthHelper::FromPixels(-1); });
        });
        run(L"grid-zero-dimensions", []
        {
            auto grid = load_grid_fixture("CanSetCellDimensionsToZero");
            Rectangle child;
            grid.Children().Append(child);
            Grid::SetRow(child, 1);
            Grid::SetColumn(child, 1);
            Host host({ 400, 400 });
            host.content(grid);
            host.render();
            CHECK(child.ActualWidth() == 0 && child.ActualHeight() == 0);
        });
        run(L"grid-pixel-dimensions", []
        {
            Grid grid;
            controls::RowDefinition row;
            controls::ColumnDefinition column;
            row.Height(GridLengthHelper::FromPixels(30));
            column.Width(GridLengthHelper::FromPixels(30));
            grid.RowDefinitions().Append(row);
            grid.ColumnDefinitions().Append(column);
            Rectangle child;
            grid.Children().Append(child);
            Host host({ 400, 400 });
            host.content(grid);
            host.render();
            verify_grid_square(child, 30);
        });
        run(L"grid-pixel-rounding", []
        {
            Grid grid;
            grid.Width(400);
            controls::ColumnDefinition pixel, star;
            pixel.Width(GridLengthHelper::FromValueAndType(100.25, GridUnitType::Pixel));
            star.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            grid.ColumnDefinitions().Append(pixel);
            grid.ColumnDefinitions().Append(star);
            Rectangle child;
            grid.Children().Append(child);
            Grid::SetColumnSpan(child, 2);
            Host host({ 400, 400 });
            host.content(grid);
            host.render();
            CHECK(controls::Primitives::LayoutInformation::GetAvailableSize(child).Width == 400);
        });
        run(L"grid-equal-star-sizes", []
        {
            auto grid = load_grid_fixture("CanStarSizedCellsEquallyDivideAllocatedSpace");
            Rectangle first, second;
            grid.Children().Append(first);
            grid.Children().Append(second);
            Grid::SetRow(second, 1);
            Grid::SetColumn(second, 1);
            Host host({ 400, 400 });
            host.content(grid);
            host.render();
            CHECK(first.ActualWidth() == second.ActualWidth() && first.ActualHeight() == second.ActualHeight());
        });
        run(L"grid-negative-star-weight", []
        {
            verify_grid_argument_error([] { GridLengthHelper::FromValueAndType(-1, GridUnitType::Star); });
            verify_grid_argument_error([] { GridLengthHelper::FromValueAndType(-1, GridUnitType::Star); });
        });

        auto verify_empty_cell = [](std::string_view name)
        {
            auto grid = load_grid_fixture(name);
            Rectangle child;
            grid.Children().Append(child);
            Host host({ 400, 400 });
            host.content(grid);
            host.render();
            CHECK(child.ActualWidth() == 0 && child.ActualHeight() == 0);
        };
        run(L"grid-zero-star-weight", [&] { verify_empty_cell("CanZeroWeightedCellsShrinkToZeroSize"); });
        run(L"grid-empty-auto-cell", [&] { verify_empty_cell("CanAutoSizeCellDefaultToZero"); });
        run(L"grid-proportional-star-sizes", []
        {
            auto grid = load_grid_fixture("CanDivideAllocatedSpacingCorrectlyAccordingToStarWeightings");
            grid.Width(700);
            grid.Height(700);
            for (int index = 0; index < 3; ++index)
            {
                Rectangle child;
                grid.Children().Append(child);
                Grid::SetRow(child, index);
                Grid::SetColumn(child, index);
            }
            Host host({ 700, 700 });
            host.content(grid);
            host.render();
            constexpr double expected[]{ 100, 200, 400 };
            for (uint32_t index = 0; index < 3; ++index)
                verify_grid_square(grid.Children().GetAt(index).as<ui::FrameworkElement>(), expected[index]);
        });
        run(L"grid-column-span-scroll-viewport", []
        {
            auto grid = load_grid_fixture("CanLayoutWithColumnSpan");
            Rectangle child;
            child.Width(100);
            child.Height(100);
            grid.Children().Append(child);
            Grid::SetColumn(child, 1);
            Grid::SetColumnSpan(child, 2);

            controls::ScrollViewer viewer;
            Rectangle content;
            content.Fill(media::SolidColorBrush(winrt::Microsoft::UI::Colors::Red()));
            content.Width(100);
            content.Height(8000);
            viewer.Content(content);
            grid.Children().Append(viewer);
            Grid::SetRow(viewer, 1);
            Host host({ 400, 400 });
            host.content(grid);
            host.render();
            CHECK(viewer.ActualHeight() == viewer.ViewportHeight());
        });

        auto verify_invalid_span = [](int span)
        {
            Rectangle child;
            verify_grid_argument_error([&] { Grid::SetColumnSpan(child, span); });
            verify_grid_argument_error([&] { Grid::SetRowSpan(child, span); });
        };
        run(L"grid-negative-span", [&] { verify_invalid_span(-1); });
        run(L"grid-zero-span", [&] { verify_invalid_span(0); });

        auto verify_span = [](std::string_view name, int span, double expected, bool exact)
        {
            auto grid = load_grid_fixture(name);
            grid.Width(30);
            grid.Height(30);
            Rectangle child;
            grid.Children().Append(child);
            Grid::SetRowSpan(child, span);
            Grid::SetColumnSpan(child, span);
            Host host({ 400, 400 });
            host.content(grid);
            host.render();
            if (exact)
                CHECK(child.ActualWidth() == expected && child.ActualHeight() == expected);
            else
                verify_grid_square(child, expected);
        };
        run(L"grid-partial-span", [&] { verify_span("CanSpanRowsAndColumns", 2, 20, true); });
        run(L"grid-full-span", [&] { verify_span("CanSpanAllRowsAndColumns", 3, 30, false); });
        run(L"grid-span-beyond-definitions", [&] { verify_span("CanSetSpanToMoreThanTotalRowsAndColumns", 4, 30, false); });
        run(L"grid-definition-content-property", []
        {
            using Unit = ui::GridUnitType;
            auto rows = load_grid_fixture("RowDefinitionContent").RowDefinitions();
            auto columns = load_grid_fixture("ColumnDefinitionContent").ColumnDefinitions();
            CHECK(rows.Size() == 4 && columns.Size() == 4);
            CHECK(rows.GetAt(0).Height() == ui::GridLength{ 50, Unit::Pixel });
            CHECK(rows.GetAt(1).Height().GridUnitType == Unit::Auto);
            CHECK(rows.GetAt(2).Height() == ui::GridLength{ 1, Unit::Star });
            CHECK(rows.GetAt(3).Height() == ui::GridLength{ 1, Unit::Star });
            CHECK(columns.GetAt(0).Width() == ui::GridLength{ 50, Unit::Pixel });
            CHECK(columns.GetAt(1).Width().GridUnitType == Unit::Auto);
            CHECK(columns.GetAt(2).Width() == ui::GridLength{ 1, Unit::Star });
            CHECK(columns.GetAt(3).Width() == ui::GridLength{ 1, Unit::Star });

            for (auto fixture : { "ColumnDefinitionMaxAttribute", "ColumnDefinitionMaxElement" })
            {
                auto column = load_grid_fixture(fixture).ColumnDefinitions().GetAt(0);
                CHECK(column.Width() == ui::GridLength{ 50, Unit::Pixel } && column.MaxWidth() == 400);
            }
            for (auto fixture : { "RowDefinitionMaxAttribute", "RowDefinitionMaxElement" })
            {
                auto row = load_grid_fixture(fixture).RowDefinitions().GetAt(0);
                CHECK(row.Height() == ui::GridLength{ 50, Unit::Pixel } && row.MaxHeight() == 400);
            }

            for (auto fixture : { "ColumnDefinitionInvalidContent", "RowDefinitionInvalidContent" })
            {
                bool rejected = false;
                try
                {
                    load_grid_fixture(fixture);
                }
                catch (hresult_error const&)
                {
                    rejected = true;
                }
                CHECK(rejected);
            }
        });
    }

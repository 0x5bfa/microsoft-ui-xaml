// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

    void grid_rendering_tests(auto const& run)
    {
        using controls::Grid;
        using winrt::Microsoft::UI::Colors;
        auto compare = [](Host& host, std::string_view baseline, unsigned phase = 0)
        {
            host.render();
            std::string name(baseline);
            if (phase) name += "." + std::to_string(phase);
            verify_layout_rendering(host.frame, "grid", name);
        };
        auto make_root = [](Grid const& grid)
        {
            Grid root;
            root.Background(media::SolidColorBrush(Colors::Purple()));
            root.Children().Append(grid);
            return root;
        };

        run(L"grid-layout-reattachment", [&]
        {
            auto grid = load_grid_fixture("CanPerformLayout");
            Host host({ 400, 400 });
            host.content(grid);
            constexpr auto master = "controls_grid_gridintegrationtests_canperformlayout";
            compare(host, master, 1);

            auto children = grid.Children();
            for (int index = 0; index < 3; ++index)
            {
                auto child = children.GetAt(index).as<ui::FrameworkElement>();
                Grid::SetRow(child, index);
                Grid::SetColumn(child, 0);
            }
            compare(host, master, 2);
            Grid::SetRowSpan(children.GetAt(3).as<ui::FrameworkElement>(), 1);
            Grid::SetColumnSpan(children.GetAt(4).as<ui::FrameworkElement>(), 1);
            compare(host, master, 3);
            CHECK(grid.DesiredSize().Width == 150 && grid.DesiredSize().Height == 150);
        });

        run(L"grid-minimum-definition-range", [&]
        {
            using ui::GridLengthHelper;
            using Unit = ui::GridUnitType;
            auto grid = load_grid_fixture("ValidateEnsureMinSizeInDefinitionRange");
            Host host({ 400, 400 });
            host.content(make_root(grid));
            constexpr auto master = "Controls_Grid_GridIntegrationTests_ValidateEnsureMinSizeInDefinitionRange";
            auto spacing = [&](double value)
            {
                grid.RowSpacing(value);
                grid.ColumnSpacing(value);
            };
            auto columns = grid.ColumnDefinitions();
            auto first = columns.GetAt(0);
            auto second = columns.GetAt(1);

            compare(host, master, 1);
            spacing(10);
            compare(host, master, 2);
            spacing(0);
            first.Width(GridLengthHelper::FromValueAndType(1, Unit::Star));
            second.Width(GridLengthHelper::FromValueAndType(1, Unit::Star));
            compare(host, master, 3);
            spacing(10);
            compare(host, master, 4);
            spacing(0);
            first.Width(GridLengthHelper::FromValueAndType(1, Unit::Auto));
            second.Width(GridLengthHelper::FromValueAndType(50, Unit::Pixel));
            compare(host, master, 5);
            spacing(10);
            compare(host, master, 6);
            spacing(0);
            grid.Children().GetAt(0).as<controls::Border>().Child().as<controls::TextBlock>()
                .Text(L"hello world hello world hello world hello world hello world");
            first.Width(GridLengthHelper::FromValueAndType(1, Unit::Auto));
            first.MaxWidth(50);
            second.Width(GridLengthHelper::FromValueAndType(50, Unit::Pixel));
            second.MaxWidth(50);
            compare(host, master, 7);
            spacing(10);
            compare(host, master, 8);
        });

        run(L"grid-simple-border-chrome", [&]
        {
            auto grid = load_grid_fixture("BorderChromeForSimpleGrid");
            Host host({ 600, 600 });
            host.content(grid);
            constexpr auto master = "Controls_Grid_GridIntegrationTests_BorderChromeForSimpleGrid";
            compare(host, master, 1);
            grid.BorderThickness({ 20, 50, 0, 0 });
            grid.Padding({ 10, 20, 30, 40 });
            compare(host, master, 2);
            grid.BorderBrush(media::SolidColorBrush(Colors::Green()));
            compare(host, master, 3);
            CHECK(grid.DesiredSize().Width == 170 && grid.DesiredSize().Height == 137);
        });

        run(L"grid-complex-border-chrome", [&]
        {
            auto grid = load_grid_fixture("BorderChromeForComplexGrid");
            Host host({ 600, 600 });
            host.content(grid);
            compare(host, "Controls_Grid_GridIntegrationTests_BorderChromeForComplexGrid");
            CHECK(grid.DesiredSize().Width == 180 && grid.DesiredSize().Height == 180);
        });

        run(L"grid-spacing", [&]
        {
            auto grid = load_grid_fixture("ValidateSpacing");
            Host host({ 400, 400 });
            host.content(make_root(grid));
            constexpr auto master = "Controls_Grid_GridIntegrationTests_ValidateSpacing";
            compare(host, master, 1);
            grid.RowSpacing(-10);
            compare(host, master, 2);
        });

        run(L"grid-spacing-with-spans", [&]
        {
            auto grid = load_grid_fixture("ValidateSpacingWithSpans");
            Host host({ 400, 400 });
            host.content(make_root(grid));
            constexpr auto master = "Controls_Grid_GridIntegrationTests_ValidateSpacingWithSpans";
            compare(host, master, 1);
            grid.RowSpacing(-10);
            grid.ColumnSpacing(-10);
            compare(host, master, 2);
        });
    }

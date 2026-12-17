// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

    using StackOrientation = controls::Orientation;
    using StackPoint = winrt::Windows::Foundation::Point;

    struct StackChild
    {
        double width;
        double height;
        bool visible = true;
    };

    void append_stack_child(controls::StackPanel const& panel, StackChild item, bool blue = false)
    {
        using winrt::Microsoft::UI::Colors;
        ui::Shapes::Rectangle child;
        child.Width(item.width);
        child.Height(item.height);
        child.Fill(media::SolidColorBrush(blue ? Colors::Blue() : Colors::Red()));
        child.Visibility(item.visible ? ui::Visibility::Visible : ui::Visibility::Collapsed);
        panel.Children().Append(child);
    }

    controls::StackPanel stack_layout_fixture(StackOrientation orientation, std::span<StackChild const> items)
    {
        controls::StackPanel panel;
        panel.Width(300);
        panel.Height(300);
        panel.Orientation(orientation);
        for (auto item : items) append_stack_child(panel, item);
        return panel;
    }

    void verify_stack_positions(controls::StackPanel const& panel, std::span<StackPoint const> expected)
    {
        CHECK(expected.size() == panel.Children().Size());
        for (uint32_t index = 0; index < expected.size(); ++index)
        {
            const auto position = panel.Children().GetAt(index).TransformToVisual(panel).TransformPoint({});
            CHECK(std::round(position.X) == std::round(expected[index].X));
            CHECK(std::round(position.Y) == std::round(expected[index].Y));
        }
    }

    void verify_stack_desired_size(controls::StackPanel const& panel, float width, float height)
    {
        CHECK(std::round(panel.DesiredSize().Width) == width);
        CHECK(std::round(panel.DesiredSize().Height) == height);
    }

    void verify_stack_snap_points(StackOrientation orientation)
    {
        using Alignment = controls::Primitives::SnapPointsAlignment;
        controls::StackPanel panel;
        panel.Orientation(orientation);
        panel.AreScrollSnapPointsRegular(true);
        unsigned horizontalChanges = 0;
        unsigned verticalChanges = 0;
        Host host({ 400, 400 });
        host.content(panel);
        host.render();
        auto horizontal = panel.HorizontalSnapPointsChanged([&](auto const&, auto const&) { ++horizontalChanges; });
        auto vertical = panel.VerticalSnapPointsChanged([&](auto const&, auto const&) { ++verticalChanges; });
        bool isHorizontal = orientation == StackOrientation::Horizontal;
        const auto& changes = isHorizontal ? horizontalChanges : verticalChanges;
        float interval = isHorizontal ? 50.0f : 25.0f;

        append_stack_child(panel, { 50, 25 });
        append_stack_child(panel, { 50, 25 });
        host.render();
        CHECK(changes > 0);
        float offset{};
        CHECK(panel.GetRegularSnapPoints(orientation, Alignment::Near, offset) == interval);

        panel.AreScrollSnapPointsRegular(false);
        auto verify_irregular = [&](uint32_t count)
        {
            auto nearPoints = panel.GetIrregularSnapPoints(orientation, Alignment::Near);
            auto center = panel.GetIrregularSnapPoints(orientation, Alignment::Center);
            auto farPoints = panel.GetIrregularSnapPoints(orientation, Alignment::Far);
            CHECK(nearPoints.Size() == count && center.Size() == count && farPoints.Size() == count);
            for (uint32_t index = 0; index < count; ++index)
            {
                CHECK(nearPoints.GetAt(index) == interval * index);
                CHECK(center.GetAt(index) == interval * (index + 0.5f));
                CHECK(farPoints.GetAt(index) == interval * (index + 1));
            }
        };
        verify_irregular(2);
        host.render();

        const auto previousChanges = changes;
        append_stack_child(panel, { 50, 25 });
        host.render();
        CHECK(changes > previousChanges);
        verify_irregular(3);
        panel.HorizontalSnapPointsChanged(horizontal);
        panel.VerticalSnapPointsChanged(vertical);
    }

    void verify_stack_insertion_indexes(StackOrientation orientation)
    {
        controls::StackPanel panel;
        panel.Width(300);
        panel.Height(300);
        panel.Orientation(orientation);
        for (unsigned index = 0; index < 4; ++index)
            append_stack_child(panel, { 100, 100 }, index % 2 != 0);
        Host host({ 400, 400 });
        host.content(panel);
        host.render();

        auto insertion = panel.as<controls::IInsertionPanel>();
        auto point_at = [orientation](float offset) -> StackPoint
        {
            return orientation == StackOrientation::Vertical ? StackPoint{ 50, offset } : StackPoint{ offset, 50 };
        };
        struct Probe
        {
            float offset;
            int32_t first;
            std::optional<int32_t> second;
        };
        constexpr Probe probes[]{
            { 10, -1, 0 }, { 60, 0, 1 }, { 140, 0, 1 }, { 150, 0, 1 }, { 160, 1, 2 }, { 240, 1, 2 },
            { 410, 3, std::nullopt }, { 450, 3, std::nullopt }, { 460, 3, std::nullopt }
        };
        for (auto const& probe : probes)
        {
            int32_t first{}, second{};
            insertion.GetInsertionIndexes(point_at(probe.offset), first, second);
            CHECK(first == probe.first && (!probe.second || second == *probe.second));
        }

        controls::StackPanel empty;
        empty.Orientation(orientation);
        int32_t first{}, second{};
        empty.as<controls::IInsertionPanel>().GetInsertionIndexes(point_at(10), first, second);
        CHECK(first == -1);

        HRESULT result = S_OK;
        std::thread worker([&]
        {
            init_apartment();
            try
            {
                insertion.GetInsertionIndexes(point_at(10), first, second);
            }
            catch (hresult_error const& error)
            {
                result = error.code();
            }
            uninit_apartment();
        });
        worker.join();
        CHECK(result == RPC_E_WRONG_THREAD);
    }

    void verify_stack_dependency_properties()
    {
        using Stack = controls::StackPanel;
        using Sizing = controls::BackgroundSizing;
        Stack panel;
        auto check_sizing = [&](Sizing sizing)
        {
            CHECK(panel.BackgroundSizing() == sizing);
            CHECK(unbox_value<Sizing>(panel.GetValue(Stack::BackgroundSizingProperty())) == sizing);
        };
        auto check_spacing = [&](double spacing)
        {
            CHECK(panel.Spacing() == spacing);
            CHECK(unbox_value<double>(panel.GetValue(Stack::SpacingProperty())) == spacing);
        };
        check_sizing(Sizing::InnerBorderEdge);
        check_spacing(0);
        CHECK(unbox_value<StackOrientation>(panel.GetValue(Stack::OrientationProperty())) == StackOrientation::Vertical);
        CHECK(!unbox_value<bool>(panel.GetValue(Stack::AreScrollSnapPointsRegularProperty())));
        CHECK(!panel.GetValue(Stack::BorderBrushProperty()));
        CHECK(unbox_value<ui::Thickness>(panel.GetValue(Stack::BorderThicknessProperty())) == ui::Thickness{});
        CHECK(unbox_value<ui::Thickness>(panel.GetValue(Stack::PaddingProperty())) == ui::Thickness{});
        CHECK(unbox_value<ui::CornerRadius>(panel.GetValue(Stack::CornerRadiusProperty())) == ui::CornerRadius{});

        media::SolidColorBrush brush(winrt::Microsoft::UI::Colors::Yellow());
        panel.BackgroundSizing(Sizing::OuterBorderEdge);
        panel.BorderBrush(brush);
        panel.BorderThickness({ 1, 2, 3, 4 });
        panel.CornerRadius({ 5, 6, 7, 8 });
        panel.Padding({ 9, 10, 11, 12 });
        panel.Spacing(12.5);
        panel.Orientation(StackOrientation::Horizontal);
        panel.AreScrollSnapPointsRegular(true);

        check_sizing(Sizing::OuterBorderEdge);
        check_spacing(12.5);
        CHECK(panel.BorderBrush() == brush && panel.GetValue(Stack::BorderBrushProperty()).as<media::Brush>() == brush);
        CHECK(unbox_value<ui::Thickness>(panel.GetValue(Stack::BorderThicknessProperty())) == ui::Thickness{ 1, 2, 3, 4 });
        CHECK(unbox_value<ui::Thickness>(panel.GetValue(Stack::PaddingProperty())) == ui::Thickness{ 9, 10, 11, 12 });
        CHECK(unbox_value<ui::CornerRadius>(panel.GetValue(Stack::CornerRadiusProperty())) == ui::CornerRadius{ 5, 6, 7, 8 });
        CHECK(panel.CornerRadius() == ui::CornerRadius{ 5, 6, 7, 8 });
        CHECK(unbox_value<StackOrientation>(panel.GetValue(Stack::OrientationProperty())) == StackOrientation::Horizontal);
        CHECK(unbox_value<bool>(panel.GetValue(Stack::AreScrollSnapPointsRegularProperty())));

        panel.SetValue(Stack::BackgroundSizingProperty(), box_value(Sizing::InnerBorderEdge));
        panel.SetValue(Stack::SpacingProperty(), box_value(3.0));
        check_sizing(Sizing::InnerBorderEdge);
        check_spacing(3);
    }

    void stack_panel_automation_bounds()
    {
        WNDCLASSW windowClass{};
        windowClass.hInstance = GetModuleHandleW(nullptr);
        windowClass.lpfnWndProc = DefWindowProcW;
        windowClass.lpszClassName = L"WinUI.StackPanelAutomationTest";
        CHECK(RegisterClassW(&windowClass));

        auto hwnd = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, windowClass.lpszClassName,
            L"WinUI StackPanel test", WS_POPUP, 40, 40, 400, 400, nullptr, nullptr, windowClass.hInstance, nullptr);
        CHECK(hwnd);
        Host host({ 400, 400 }, hwnd, 1.0);
        controls::StackPanel panel;
        panel.HorizontalAlignment(ui::HorizontalAlignment::Left);
        panel.VerticalAlignment(ui::VerticalAlignment::Top);
        panel.Width(100);
        panel.Height(100);
        panel.Background(media::SolidColorBrush(winrt::Microsoft::UI::Colors::Purple()));
        host.content(panel);
        ui::Automation::AutomationProperties::SetName(panel, L"stackPanel");
        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        host.render();

        test::automation::inspect_process_with_mode(hwnd, L"--stack-panel-client");
        host.close();
        CHECK(DestroyWindow(hwnd));
        CHECK(UnregisterClassW(windowClass.lpszClassName, windowClass.hInstance));
    }

    void stack_panel_tests(auto const& run)
    {
        auto check_uniform = [](StackOrientation orientation, std::span<StackPoint const> expected)
        {
            controls::StackPanel panel;
            panel.Width(300);
            panel.Height(300);
            panel.Orientation(orientation);
            for (unsigned index = 0; index < 3; ++index)
                append_stack_child(panel, { 100, 100 }, index % 2 != 0);
            Host host({ 400, 400 });
            host.content(panel);
            host.render();
            verify_stack_positions(panel, expected);
        };
        run(L"stack-panel-items-horizontal", [&]
        {
            constexpr StackPoint expected[]{ { 0, 100 }, { 100, 100 }, { 200, 100 } };
            check_uniform(StackOrientation::Horizontal, expected);
        });
        run(L"stack-panel-items-vertical", [&]
        {
            constexpr StackPoint expected[]{ { 100, 0 }, { 100, 100 }, { 100, 200 } };
            check_uniform(StackOrientation::Vertical, expected);
        });

        auto check_variable = [](StackOrientation orientation, std::span<StackChild const> items,
            std::span<StackPoint const> expected)
        {
            auto panel = stack_layout_fixture(orientation, items);
            Host host({ 400, 400 });
            host.content(panel);
            host.render();
            verify_stack_positions(panel, expected);
        };
        static constexpr StackChild variableVertical[]{ { 50, 100 }, { 300, 200, false }, { 200, 25 }, { 100, 75 } };
        run(L"stack-panel-variable-items-horizontal", [&]
        {
            constexpr StackChild items[]{ { 100, 50 }, { 300, 200, false }, { 25, 200 }, { 75, 100 } };
            constexpr StackPoint expected[]{ { 0, 125 }, { 0, 0 }, { 100, 50 }, { 125, 100 } };
            check_variable(StackOrientation::Horizontal, items, expected);
        });
        run(L"stack-panel-variable-items-vertical", [&]
        {
            constexpr StackPoint expected[]{ { 125, 0 }, { 0, 0 }, { 50, 100 }, { 100, 125 } };
            check_variable(StackOrientation::Vertical, variableVertical, expected);
        });
        run(L"stack-panel-orientation-change", []
        {
            constexpr StackChild items[]{ { 50, 100 }, { 200, 25 }, { 100, 75 } };
            constexpr StackPoint vertical[]{ { 125, 0 }, { 50, 100 }, { 100, 125 } };
            constexpr StackPoint horizontal[]{ { 0, 100 }, { 50, 137.5f }, { 250, 112.5f } };
            auto panel = stack_layout_fixture(StackOrientation::Vertical, items);
            Host host({ 400, 400 });
            host.content(panel);
            host.render();
            verify_stack_positions(panel, vertical);
            verify_layout_rendering(host.frame, "stackpanel", "controls_stackpanel_stackpanelintegrationtests_canchangeorientation.vertical");
            panel.Orientation(StackOrientation::Horizontal);
            host.render();
            verify_stack_positions(panel, horizontal);
            verify_layout_rendering(host.frame, "stackpanel", "controls_stackpanel_stackpanelintegrationtests_canchangeorientation.horizontal");
            panel.Orientation(StackOrientation::Vertical);
            host.render();
            verify_stack_positions(panel, vertical);
            verify_layout_rendering(host.frame, "stackpanel", "controls_stackpanel_stackpanelintegrationtests_canchangeorientation.vertical");
        });

        auto check_desired_size = [&](auto test)
        {
            auto panel = stack_layout_fixture(StackOrientation::Vertical, variableVertical);
            Host host({ 400, 400 });
            host.content(panel);
            host.render();
            verify_stack_desired_size(panel, 300, 300);
            panel.ClearValue(ui::FrameworkElement::WidthProperty());
            panel.ClearValue(ui::FrameworkElement::HeightProperty());
            host.render();
            verify_stack_desired_size(panel, 200, 200);
            test(panel, host);
        };
        run(L"stack-panel-auto-size", [&]
        {
            check_desired_size([](auto const& panel, Host& host)
            {
                panel.Orientation(StackOrientation::Horizontal);
                host.render();
                verify_stack_desired_size(panel, 350, 100);
            });
        });
        run(L"stack-panel-min-size", [&]
        {
            check_desired_size([](auto const& panel, Host& host)
            {
                panel.MinWidth(250);
                panel.MinHeight(150);
                host.render();
                verify_stack_desired_size(panel, 250, 200);
                panel.Orientation(StackOrientation::Horizontal);
                host.render();
                verify_stack_desired_size(panel, 350, 150);
            });
        });
        run(L"stack-panel-max-size", [&]
        {
            check_desired_size([](auto const& panel, Host& host)
            {
                panel.MaxWidth(175);
                panel.MaxHeight(50);
                host.render();
                verify_stack_desired_size(panel, 175, 50);
                panel.Orientation(StackOrientation::Horizontal);
                host.render();
                verify_stack_desired_size(panel, 175, 50);
            });
        });
        run(L"stack-panel-snap-points", []
        {
            verify_stack_snap_points(StackOrientation::Horizontal);
            verify_stack_snap_points(StackOrientation::Vertical);
        });
        run(L"stack-panel-insertion-vertical", [] { verify_stack_insertion_indexes(StackOrientation::Vertical); });
        run(L"stack-panel-insertion-horizontal", [] { verify_stack_insertion_indexes(StackOrientation::Horizontal); });
        run(L"stack-panel-dependency-properties", verify_stack_dependency_properties);
        run(L"stack-panel-automation-bounds", stack_panel_automation_bounds);
    }

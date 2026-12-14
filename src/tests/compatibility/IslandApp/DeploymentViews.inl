// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

// Included after Island in IslandApp.cpp, built with the M0 projection.
    void show_component(Island& island, xaml::FrameworkElement const& control)
    {
        auto scale = island.panel.XamlRoot().RasterizationScale();
        int width = int(400 * scale), height = int(240 * scale);
        CHECK(SetWindowPos(island.hwnd, nullptr, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE));
        island.source.SiteBridge().MoveAndResize({ 0, 0, width, height });
        island.panel.Width(400);
        island.panel.Height(240);
        control.Width(400);
        control.Height(240);
        island.panel.Child(control);
        until([&] { return control.IsLoaded() && control.ActualWidth() == 400 && control.ActualHeight() == 240; },
            "component layout");
        CHECK(control.XamlRoot() == island.panel.XamlRoot());
    }

    void deployment_charts()
    {
        namespace charts = xaml::Controls::Charts;
        auto resources = xaml::Application::Current().Resources().MergedDictionaries();
        resources.Append(xaml::Controls::XamlControlsResources());
        charts::XamlChartsResources palette;
        CHECK(palette.Source() && palette.ThemeDictionaries().HasKey(box_value(L"Default")));
        resources.Append(palette);
        xaml::XamlTypeInfo::XamlControlsChartsXamlMetaDataProvider provider;
        auto type = provider.GetXamlType(hstring(L"Microsoft.UI.Xaml.Controls.Charts.Chart"));
        CHECK(type && type.IsConstructible());
        auto chart = type.ActivateInstance().as<charts::Chart>();
        auto values = single_threaded_observable_vector<double>({ 1, 3, 5, 7, 9 });
        charts::Samples samples;
        samples.ItemsSource(values);
        charts::LineSeries line;
        line.YValues(samples);
        line.Stroke(xaml::Media::SolidColorBrush(Color{ 255, 255, 0, 255 }));
        line.StrokeThickness(6);
        chart.ShowLegend(false);
        chart.Data().Append(samples);
        chart.Series().Append(line);
        Island island(0, { 255, 255, 255, 255 }, true);
        show_component(island, chart);
        {
            test::WindowPixels output(island.hwnd);
            until([&] { return output.series(true); }, "rising line");
            std::puts("charts rising");
            double reversed[]{ 9, 7, 5, 3, 1 };
            values.ReplaceAll(reversed);
            until([&] { return output.series(false); }, "falling line after data change");
        }
        island.close();
        std::puts("result charts rising falling");
    }

#ifdef MUX_PRERELEASE
    xaml::Controls::TextBlock find_cell(xaml::DependencyObject const& node, hstring const& value)
    {
        using Tree = xaml::Media::VisualTreeHelper;
        if (auto text = node.try_as<xaml::Controls::TextBlock>(); text && text.Text() == value &&
            text.IsLoaded() && text.ActualWidth() > 0 && text.ActualHeight() > 0) return text;
        auto count = Tree::GetChildrenCount(node);
        for (int i = 0; i < count; ++i)
            if (auto text = find_cell(Tree::GetChild(node, i), value)) return text;
        return nullptr;
    }
#endif

    void deployment_tabular()
    {
        auto resources = xaml::Application::Current().Resources().MergedDictionaries();
        resources.Append(xaml::Controls::XamlControlsResources());
        hstring name{ L"Microsoft.UI.Xaml.Controls.Tabular.TableView" };
#ifdef MUX_PRERELEASE
        namespace tabular = xaml::Controls::Tabular;
        tabular::TabularControlsResources palette;
        CHECK(palette.Source() && palette.Source().AbsoluteUri() ==
            L"ms-appx:///Microsoft.UI.Xaml.Controls.Tabular/Themes/themeresources.xaml");
        CHECK(unbox_value<double>(palette.Lookup(box_value(L"TableViewRowMinHeightMedium"))) == 32);
        for (auto key : { L"Default", L"Light", L"HighContrast" })
        {
            auto dictionary = palette.ThemeDictionaries().Lookup(box_value(hstring(key))).as<xaml::ResourceDictionary>();
            CHECK(dictionary.HasKey(box_value(L"TableViewRowBackgroundBrush")));
        }
        resources.Append(palette);
        xaml::XamlTypeInfo::XamlControlsTabularXamlMetaDataProvider provider;
        auto type = provider.GetXamlType(name);
        CHECK(type && type.IsConstructible());
        auto table = type.ActivateInstance().as<tabular::TableView>();
        tabular::TableViewColumn column;
        column.Header(box_value(L"City"));
        column.Width({ 200, xaml::GridUnitType::Pixel });
        column.DisplayMemberBinding(xaml::Data::Binding());
        table.Columns().Append(column);
        table.SelectionMode(tabular::TableViewSelectionMode::Single);
        auto items = single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>(
            { box_value(L"Osaka"), box_value(L"Tokyo") });
        table.ItemsSource(items);
        Island island(0, { 255, 255, 255, 255 }, true);
        show_component(island, table);
        until([&] { return find_cell(table, L"Osaka") && find_cell(table, L"Tokyo"); }, "bound TableView cells");
        using Tree = xaml::Media::VisualTreeHelper;
        auto node = Tree::GetParent(find_cell(table, L"Tokyo"));
        while (node && !node.try_as<tabular::TableViewRow>()) node = Tree::GetParent(node);
        CHECK(node);
        auto row = node.as<tabular::TableViewRow>();
        CHECK(!row.IsSelected() && table.SelectedIndex() == -1);
        std::string changes;
        auto token = table.SelectionChanged(auto_revoke, [&](auto const&, auto const& args)
        {
            if (args.AddedItems().Size() == 1 && !args.RemovedItems().Size() &&
                args.AddedItems().GetAt(0) == items.GetAt(1)) changes += '+';
            else if (args.RemovedItems().Size() == 1 && !args.AddedItems().Size() &&
                args.RemovedItems().GetAt(0) == items.GetAt(1)) changes += '-';
            else changes += '?';
        });
        table.Select(1);
        CHECK(table.SelectedIndex() == 1 && table.SelectedItem() == items.GetAt(1) && table.IsSelected(1));
        until([&] { return row.IsSelected(); }, "selected TableView row");
        table.DeselectAll();
        CHECK(table.SelectedIndex() == -1 && !table.SelectedItem() && !table.IsSelected(1));
        until([&] { return !row.IsSelected(); }, "cleared TableView row");
        CHECK(changes == "+-");
        token.revoke();
        island.close();
        std::puts("result tabular Osaka Tokyo +-");
#else
        xaml::XamlTypeInfo::XamlControlsXamlMetaDataProvider provider;
        CHECK(!provider.GetXamlType(name));
        CHECK(!provider.GetXamlType(hstring(L"Microsoft.UI.Xaml.Controls.Tabular.TabularControlsResources")));
        CHECK(!GetModuleHandleW(L"Microsoft.UI.Xaml.Controls.Tabular.dll"));
        std::puts("result tabular absent");
#endif
    }

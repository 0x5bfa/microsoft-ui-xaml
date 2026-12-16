// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

    template <typename Control>
    void verify_control_activation(std::wstring_view name)
    {
        CHECK(Control{});
        std::wstring markup = L"<";
        markup += name;
        markup += L" xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation'/>";
        CHECK(ui::Markup::XamlReader::Load(hstring(markup)).try_as<Control>());
    }

    void verify_control_tree_lifetime(ui::FrameworkElement const& element)
    {
        int loaded = 0;
        int unloaded = 0;
        auto loadedToken = element.Loaded([&](auto const&, auto const&) { ++loaded; });
        auto unloadedToken = element.Unloaded([&](auto const&, auto const&) { ++unloaded; });
        Host host({ 200, 200 });
        host.content(element);
        host.render();
        CHECK(loaded == 1 && unloaded == 0 && element.IsLoaded() && element.XamlRoot() == host.root);

        host.content(nullptr);
        host.render();
        CHECK(loaded == 1 && unloaded == 1 && !element.IsLoaded() && !element.XamlRoot());
        element.Loaded(loadedToken);
        element.Unloaded(unloadedToken);
    }

    template <typename Control>
    Control find_control_visual_child(ui::DependencyObject const& parent)
    {
        for (int index = 0; index < media::VisualTreeHelper::GetChildrenCount(parent); ++index)
        {
            auto child = media::VisualTreeHelper::GetChild(parent, index);
            if (auto match = child.try_as<Control>())
            {
                return match;
            }
            if (auto match = find_control_visual_child<Control>(child))
            {
                return match;
            }
        }
        return nullptr;
    }

    void control_tree_tests(auto const& run)
    {
        using winrt::Windows::Foundation::Point;
        using winrt::Windows::Foundation::Uri;
        using winrt::Microsoft::UI::Colors;
        using ui::Shapes::Rectangle;

        run(L"border-activate", [] { verify_control_activation<controls::Border>(L"Border"); });
        run(L"border-position-child", []
        {
            controls::Border border;
            border.Width(111);
            border.Height(149);
            border.Background(media::SolidColorBrush(Colors::Blue()));
            border.BorderBrush(media::SolidColorBrush(Colors::Orange()));
            border.BorderThickness({ 25, 10, 10, 25 });
            border.Margin({ 25, 10, 10, 25 });

            Rectangle child;
            child.Fill(media::SolidColorBrush(Colors::Red()));
            child.HorizontalAlignment(ui::HorizontalAlignment::Left);
            child.VerticalAlignment(ui::VerticalAlignment::Top);
            border.Child(child);

            Host host({ 200, 200 });
            host.content(border);
            host.render();

            auto offset = child.TransformToVisual(border).TransformPoint({});
            CHECK(border.BorderThickness().Left - offset.X < 0.0001);
            CHECK(border.BorderThickness().Top - offset.Y < 0.0001);
        });

        run(L"canvas-activate", [] { verify_control_activation<controls::Canvas>(L"Canvas"); });
        run(L"canvas-tree-lifetime", [] { verify_control_tree_lifetime(controls::Canvas{}); });
        run(L"canvas-place-elements", []
        {
            controls::Canvas canvas;
            canvas.Width(200);
            canvas.Height(200);
            constexpr Point positions[]{{ 100, 25 }, { 15, 150 }};
            for (auto const& position : positions)
            {
                Rectangle child;
                child.Fill(media::SolidColorBrush(Colors::Red()));
                child.Width(100);
                child.Height(100);
                controls::Canvas::SetLeft(child, position.X);
                controls::Canvas::SetTop(child, position.Y);
                canvas.Children().Append(child);
            }

            Host host({ 200, 200 });
            host.content(canvas);
            host.render();

            for (uint32_t index = 0; index < 2; ++index)
            {
                auto offset = canvas.Children().GetAt(index).TransformToVisual(canvas).TransformPoint({});
                CHECK(offset == positions[index]);
            }
        });

        run(L"bitmap-icon-activate", [] { verify_control_activation<controls::BitmapIcon>(L"BitmapIcon"); });
        run(L"bitmap-icon-tree-lifetime", [] { verify_control_tree_lifetime(controls::BitmapIcon{}); });
        run(L"bitmap-icon-properties", []
        {
            controls::BitmapIcon icon;
            CHECK(!icon.UriSource());

            Uri source(L"ms-appx:///foo");
            icon.UriSource(source);
            CHECK(icon.UriSource() && icon.UriSource().Equals(source));

            media::SolidColorBrush foreground(Colors::Red());
            icon.Foreground(foreground);
            CHECK(icon.Foreground() == foreground);
        });

        run(L"appbar-element-container-activate", []
        {
            verify_control_activation<controls::AppBarElementContainer>(L"AppBarElementContainer");
        });
        run(L"appbar-element-container-tree-lifetime", []
        {
            verify_control_tree_lifetime(controls::AppBarElementContainer{});
        });
        run(L"appbar-element-container-string-content", []
        {
            controls::AppBarElementContainer container;
            container.Content(box_value(L"Test string"));
            Host host({ 200, 200 });
            host.content(container);
            host.render();

            auto text = find_control_visual_child<controls::TextBlock>(container);
            CHECK(text && text.Text() == L"Test string");
        });
        run(L"appbar-element-container-element-content", []
        {
            controls::Button content;
            content.Content(box_value(L"Test string"));
            controls::AppBarElementContainer container;
            container.Content(content);
            Host host({ 200, 200 });
            host.content(container);
            host.render();

            auto button = find_control_visual_child<controls::Button>(container);
            CHECK(button && unbox_value<hstring>(button.Content()) == L"Test string");
        });

        run(L"user-control-activate", []
        {
            verify_control_activation<controls::UserControl>(L"UserControl");
        });
        run(L"user-control-tree-lifetime", []
        {
            verify_control_tree_lifetime(controls::UserControl{});
        });
        run(L"user-control-content", []
        {
            controls::UserControl control;
            Rectangle rectangle;
            control.Content(rectangle);
            CHECK(control.Content() == rectangle);
        });
        run(L"user-control-loading", []
        {
            controls::Page page;
            controls::UserControl control;
            int loading = 0;
            auto token = control.Loading([&](auto const&, auto const&) { ++loading; });
            Host host({ 200, 200 });
            host.content(page);
            host.render();

            page.Content(control);
            control.Content(controls::Button{});
            host.render();

            CHECK(loading == 1);
            control.Loading(token);
        });
    }

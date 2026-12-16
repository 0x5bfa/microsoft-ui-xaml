// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

    ui::DataTemplate presenter_text_template(std::wstring_view text)
    {
        std::wstring markup = L"<DataTemplate xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation'>"
            L"<TextBox Text='";
        markup += text;
        markup += L"'/></DataTemplate>";
        return ui::Markup::XamlReader::Load(hstring(markup)).as<ui::DataTemplate>();
    }

    struct PresenterTemplateSelector : controls::DataTemplateSelectorT<PresenterTemplateSelector>
    {
        ui::DataTemplate stringTemplate = presenter_text_template(L"STRING DataTemplate");
        ui::DataTemplate integerTemplate = presenter_text_template(L"INT DataTemplate");
        ui::DataTemplate doubleTemplate = presenter_text_template(L"DOUBLE DataTemplate");

        ui::DataTemplate SelectTemplateCore(Object const& item)
        {
            auto value = item.try_as<Windows::Foundation::IPropertyValue>();
            if (!value) return nullptr;
            using Type = Windows::Foundation::PropertyType;
            switch (value.Type())
            {
            case Type::String: return stringTemplate;
            case Type::Int32: return integerTemplate;
            case Type::Double: return doubleTemplate;
            default: return nullptr;
            }
        }

        ui::DataTemplate SelectTemplateCore(Object const& item, ui::DependencyObject const&)
        {
            return SelectTemplateCore(item);
        }
    };

    void content_presenter_tests(auto const& run)
    {
        using Presenter = controls::ContentPresenter;
        using TextStyle = winrt::Windows::UI::Text::FontStyle;
        using TextStretch = winrt::Windows::UI::Text::FontStretch;

        run(L"content-presenter-activate", [] { verify_control_activation<Presenter>(L"ContentPresenter"); });
        run(L"content-presenter-tree-lifetime", [] { verify_control_tree_lifetime(Presenter{}); });
        run(L"content-presenter-defaults", []
        {
            ui::Application::Start([](auto const&)
            {
                ui::Application app;
                Presenter presenter;
                CHECK(!presenter.Content() && !presenter.ContentTemplate() && !presenter.ContentTemplateSelector());
                CHECK(presenter.FontSize() == 14 && presenter.FontFamily().Source() == L"Segoe UI");
                CHECK(presenter.FontWeight().Weight == 400 && presenter.FontStyle() == TextStyle::Normal);
                CHECK(presenter.FontStretch() == TextStretch::Normal && presenter.CharacterSpacing() == 0);
                auto brush = app.Resources().Lookup(box_value(L"DefaultTextForegroundThemeBrush")).as<media::Brush>();
                CHECK(brush && presenter.Foreground() == brush);
                app.Exit();
            });
        });
        run(L"content-presenter-content", []
        {
            Presenter presenter;
            ui::Shapes::Rectangle rectangle;
            presenter.Content(rectangle);
            CHECK(presenter.Content().as<ui::Shapes::Rectangle>() == rectangle);
            presenter.Content(box_value(L"Content!"));
            CHECK(unbox_value<hstring>(presenter.Content()) == L"Content!");
        });
        run(L"content-presenter-content-template", []
        {
            Presenter presenter;
            presenter.Content(box_value(L"I'm some good looking content"));
            presenter.ContentTemplate(presenter_text_template(L"{Binding}"));
            Host host({ 400, 400 });
            host.content(presenter);
            host.render();
            auto text = find_control_visual_child<controls::TextBox>(presenter);
            CHECK(text && text.Text() == L"I'm some good looking content");
        });
        run(L"content-presenter-change-template", []
        {
            Presenter presenter;
            presenter.ContentTemplate(ui::Markup::XamlReader::Load(LR"(
                <DataTemplate xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation">
                    <TextBox />
                </DataTemplate>)").as<ui::DataTemplate>());
            Host host({ 400, 400 });
            host.content(presenter);
            host.render();
            presenter.ContentTemplate(ui::Markup::XamlReader::Load(LR"(
                <DataTemplate xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation">
                    <Rectangle />
                </DataTemplate>)").as<ui::DataTemplate>());
            host.render();
        });
        run(L"content-presenter-template-selector", []
        {
            auto selector = make<PresenterTemplateSelector>().as<controls::DataTemplateSelector>();
            Presenter presenter;
            Host host({ 400, 400 });
            host.content(presenter);
            auto verify = [&](Object const& item, std::wstring_view expected)
            {
                presenter.Content(item);
                presenter.ContentTemplateSelector(nullptr);
                presenter.ContentTemplateSelector(selector);
                host.render();
                auto text = find_control_visual_child<controls::TextBox>(presenter);
                CHECK(text && std::wstring_view(text.Text()) == expected);
            };
            verify(box_value(L"some string"), L"STRING DataTemplate");
            verify(box_value(123), L"INT DataTemplate");
            verify(box_value(123.456), L"DOUBLE DataTemplate");
        });
        run(L"content-presenter-transitions", []
        {
            Presenter presenter;
            presenter.ContentTransitions(ui::Markup::XamlReader::Load(LR"(
                <TransitionCollection xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation">
                    <ContentThemeTransition />
                </TransitionCollection>)").as<media::Animation::TransitionCollection>());
            auto transition = presenter.ContentTransitions().GetAt(0);
            CHECK(transition && get_class_name(transition) == L"Microsoft.UI.Xaml.Media.Animation.ContentThemeTransition");
        });
        run(L"content-presenter-kerning", []
        {
            controls::StackPanel root;
            Presenter kerning, unkerned;
            for (auto const& presenter : { kerning, unkerned })
            {
                presenter.Content(box_value(L"Test content"));
                presenter.HorizontalAlignment(ui::HorizontalAlignment::Left);
                root.Children().Append(presenter);
            }
            ui::Documents::Typography::SetKerning(kerning, true);
            ui::Documents::Typography::SetKerning(unkerned, false);
            Host host({ 400, 400 });
            host.content(root);
            host.render();
            CHECK(kerning.ActualWidth() < unkerned.ActualWidth());
        });
        run(L"content-presenter-text-properties", []
        {
            auto root = load_fixture("fixtures/contentpresenter/ValidateTextProperties.xaml").as<controls::StackPanel>();
            auto first = root.FindName(L"contentPresenter1").as<Presenter>();
            auto second = root.FindName(L"contentPresenter2").as<Presenter>();
            auto button = root.FindName(L"button1").as<controls::Button>();
            Host host({ 400, 400 });
            host.content(root);
            host.render();

            auto third = find_control_visual_child<Presenter>(button);
            CHECK(third && third.Name() == L"ContentPresenter");
            third.OpticalMarginAlignment(ui::OpticalMarginAlignment::TrimSideBearings);
            third.TextLineBounds(ui::TextLineBounds::TrimToBaseline);
            third.TextWrapping(ui::TextWrapping::Wrap);
            third.LineStackingStrategy(ui::LineStackingStrategy::MaxHeight);
            third.MaxLines(2);
            auto buttonText = find_control_visual_child<controls::TextBlock>(third);
            auto secondText = find_control_visual_child<controls::TextBlock>(second);
            CHECK(buttonText && secondText);

            CHECK(first.OpticalMarginAlignment() == ui::OpticalMarginAlignment::None);
            CHECK(first.TextLineBounds() == ui::TextLineBounds::Full);
            CHECK(first.TextWrapping() == ui::TextWrapping::NoWrap);
            CHECK(first.LineStackingStrategy() == ui::LineStackingStrategy::MaxHeight);
            CHECK(first.MaxLines() == 0 && first.LineHeight() == 0);

            auto verify_text_properties = [](auto const& element)
            {
                CHECK(element.OpticalMarginAlignment() == ui::OpticalMarginAlignment::TrimSideBearings);
                CHECK(element.TextLineBounds() == ui::TextLineBounds::TrimToBaseline);
                CHECK(element.TextWrapping() == ui::TextWrapping::Wrap);
                CHECK(element.LineStackingStrategy() == ui::LineStackingStrategy::MaxHeight);
                CHECK(element.MaxLines() == 2 && std::floor(element.LineHeight() + 0.5) == 37);
            };
            verify_text_properties(second);
            verify_text_properties(secondText);

            CHECK(third.OpticalMarginAlignment() == buttonText.OpticalMarginAlignment());
            CHECK(third.TextLineBounds() == buttonText.TextLineBounds());
            CHECK(third.TextWrapping() == buttonText.TextWrapping());
            CHECK(third.LineStackingStrategy() == buttonText.LineStackingStrategy());
            CHECK(third.MaxLines() == buttonText.MaxLines() && third.LineHeight() == buttonText.LineHeight());
        });
    }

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

    void verify_presenter_chrome()
    {
        using controls::BackgroundSizing;
        using Presenter = controls::ContentPresenter;
        constexpr int width = 100;
        constexpr int height = 50;
        constexpr uint32_t transparent = 0x00000000;
        constexpr uint32_t yellow = 0xffffff00;
        constexpr uint32_t cyan = 0xff00ffff;
        constexpr uint32_t semitransparentYellow = 0x80808000;
        constexpr uint32_t blended = 0xff80ff7f;
        constexpr uint32_t expected[4][4][9] = {
            {
                { yellow, yellow, yellow, yellow, cyan, yellow, yellow, yellow, yellow },
                { yellow, yellow, yellow, yellow, cyan, yellow, yellow, yellow, yellow },
                { transparent, yellow, transparent, yellow, cyan, yellow, transparent, yellow, transparent },
                { transparent, yellow, transparent, yellow, cyan, yellow, transparent, yellow, transparent },
            },
            {
                { transparent, transparent, transparent, transparent, cyan, transparent, transparent, transparent, transparent },
                { cyan, cyan, cyan, cyan, cyan, cyan, cyan, cyan, cyan },
                { transparent, transparent, transparent, transparent, cyan, transparent, transparent, transparent, transparent },
                { transparent, cyan, transparent, cyan, cyan, cyan, transparent, cyan, transparent },
            },
            {
                { semitransparentYellow, semitransparentYellow, semitransparentYellow, semitransparentYellow, cyan, semitransparentYellow, semitransparentYellow, semitransparentYellow, semitransparentYellow },
                { blended, blended, blended, blended, cyan, blended, blended, blended, blended },
                { transparent, semitransparentYellow, transparent, semitransparentYellow, cyan, semitransparentYellow, transparent, semitransparentYellow, transparent },
                { transparent, blended, transparent, blended, cyan, blended, transparent, blended, transparent },
            },
            {
                { semitransparentYellow, semitransparentYellow, semitransparentYellow, semitransparentYellow, semitransparentYellow, semitransparentYellow, semitransparentYellow, semitransparentYellow, semitransparentYellow },
                { blended, blended, blended, blended, blended, blended, blended, blended, blended },
                { transparent, semitransparentYellow, transparent, semitransparentYellow, semitransparentYellow, semitransparentYellow, transparent, semitransparentYellow, transparent },
                { transparent, blended, transparent, blended, blended, blended, transparent, blended, transparent },
            },
        };

        controls::StackPanel stack;
        stack.Padding({ 4, 4, 4, 4 });
        stack.Spacing(4);
        Presenter presenters[4];
        using winrt::Windows::UI::Color;
        media::SolidColorBrush solid(Color{ 255, 255, 255, 0 });
        media::SolidColorBrush clear(Color{ 0, 0, 0, 0 });
        media::SolidColorBrush translucent(Color{ 128, 255, 255, 0 });
        for (size_t index = 0; index < 4; ++index)
        {
            auto& presenter = presenters[index];
            presenter.Width(width);
            presenter.Height(height);
            presenter.HorizontalContentAlignment(ui::HorizontalAlignment::Center);
            presenter.VerticalContentAlignment(ui::VerticalAlignment::Center);
            presenter.BorderThickness({ 10, 10, 10, 10 });
            presenter.BorderBrush(solid);
            presenter.Background(media::SolidColorBrush(Color{ 255, 0, 255, 255 }));
            presenter.BackgroundSizing(index % 2 ? BackgroundSizing::OuterBorderEdge : BackgroundSizing::InnerBorderEdge);
            if (index >= 2) presenter.CornerRadius({ 10, 10, 10, 10 });
            stack.Children().Append(presenter);
        }

        Host host({ 600, 600 });
        host.content(stack);
        using winrt::Windows::Foundation::AsyncStatus;
        using winrt::Windows::Data::Xml::Dom::XmlDocument;
        using winrt::Windows::Data::Xml::Dom::XmlElement;
        constexpr int xs[]{ 0, 49, 99 };
        constexpr int ys[]{ 0, 24, 49 };

        for (unsigned phase = 0; phase < 4; ++phase)
        {
            for (auto const& presenter : presenters)
            {
                if (phase == 1) presenter.BorderBrush(clear);
                if (phase == 2) presenter.BorderBrush(translucent);
                if (phase == 3) presenter.BorderThickness({ 0, 25, 0, 25 });
            }
            host.render();

            std::string baseline = "fixtures/contentpresenter/Controls_ContentPresenter_ContentPresenterIntegrationTests_VerifyBorderChrome.";
            baseline += std::to_string(phase + 1) + ".master.xml";
            std::ifstream source(baseline, std::ios::binary);
            CHECK(source);
            std::string xml{ std::istreambuf_iterator<char>(source), {} };
            XmlDocument master;
            master.LoadXml(to_hstring(xml));
            auto sprites = master.SelectNodes(L"//wucSpriteVisual[@SizeX='100' and @SizeY='50']");
            CHECK(sprites.Length() >= 4);

            for (size_t index = 0; index < 4; ++index)
            {
                auto const& presenter = presenters[index];
                auto origin = presenter.TransformToVisual(stack).TransformPoint({});
                bool foundInBaseline = false;
                for (auto const& node : sprites)
                {
                    auto sprite = node.as<XmlElement>();
                    double x = std::wcstod(sprite.GetAttribute(L"OffsetX").c_str(), nullptr);
                    double y = std::wcstod(sprite.GetAttribute(L"OffsetY").c_str(), nullptr);
                    if (origin.X == x && origin.Y == y)
                    {
                        foundInBaseline = true;
                        break;
                    }
                }
                CHECK(foundInBaseline);

                media::Imaging::RenderTargetBitmap bitmap;
                auto render = bitmap.RenderAsync(presenter);
                pump_stack_events_until([&] { return render.Status() != AsyncStatus::Started; });
                render.GetResults();
                CHECK(bitmap.PixelWidth() == width && bitmap.PixelHeight() == height);
                auto read = bitmap.GetPixelsAsync();
                pump_stack_events_until([&] { return read.Status() != AsyncStatus::Started; });
                auto buffer = read.GetResults();
                CHECK(buffer.Length() == width * height * sizeof(uint32_t));
                auto pixels = reinterpret_cast<uint32_t const*>(buffer.data());
                for (size_t row = 0; row < 3; ++row)
                    for (size_t column = 0; column < 3; ++column)
                        CHECK(pixels[ys[row] * width + xs[column]] == expected[phase][index][row * 3 + column]);
            }
        }
    }

    void content_presenter_tests(auto const& run)
    {
        using Presenter = controls::ContentPresenter;
        using TextStyle = winrt::Windows::UI::Text::FontStyle;
        using TextStretch = winrt::Windows::UI::Text::FontStretch;

        run(L"content-presenter-activate", [] { verify_control_activation<Presenter>(L"ContentPresenter"); });
        run(L"content-presenter-tree-lifetime", [] { verify_control_tree_lifetime(Presenter{}); });
        run(L"content-presenter-border-chrome", verify_presenter_chrome);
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

// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

    struct StackBaselineLayer
    {
        Rect bounds;
        Rect clip;
        std::array<double, 4> rgba;
        ui::Thickness border{};
        double cornerRadius{};
        bool hollow{};
    };

    void verify_stack_rendering(Surface const& frame, std::string_view baseline)
    {
        using namespace winrt::Windows::Data::Xml::Dom;
        std::string path = "fixtures/stackpanel/";
        path += baseline;
        path += ".master.xml";
        std::ifstream stream(path, std::ios::binary);
        CHECK(stream);
        std::string xml{ std::istreambuf_iterator<char>(stream), {} };
        XmlDocument master;
        master.LoadXml(to_hstring(xml));

        auto number = [](XmlElement const& element, wchar_t const* key, double fallback = 0.0)
        {
            auto text = element.GetAttribute(key);
            if (text.empty()) return fallback;
            wchar_t* end{};
            double value = std::wcstod(text.c_str(), &end);
            CHECK(end == text.c_str() + text.size());
            return value;
        };

        std::vector<StackBaselineLayer> layers;
        for (auto const& node : master.SelectNodes(L"//wucSpriteVisual"))
        {
            auto sprite = node.as<XmlElement>();
            StackBaselineLayer layer{};
            layer.bounds = { float(number(sprite, L"OffsetX")), float(number(sprite, L"OffsetY")),
                float(number(sprite, L"SizeX")), float(number(sprite, L"SizeY")) };
            CHECK(layer.bounds.Width > 0 && layer.bounds.Height > 0);
            layer.clip = layer.bounds;
            if (auto nodeClip = sprite.SelectSingleNode(L"Clip"))
            {
                auto clip = nodeClip.as<XmlElement>();
                float left = float(number(clip, L"ClipLeft"));
                float top = float(number(clip, L"ClipTop"));
                layer.clip = { layer.bounds.X + left, layer.bounds.Y + top,
                    layer.bounds.Width - left - float(number(clip, L"ClipRight")),
                    layer.bounds.Height - top - float(number(clip, L"ClipBottom")) };
            }

            auto colorNode = sprite.SelectSingleNode(L"ColorBrush");
            if (auto nodeMask = sprite.SelectSingleNode(L"MaskBrush"))
            {
                auto clip = sprite.SelectSingleNode(L"../../Clip").as<XmlElement>();
                layer.cornerRadius = number(clip, L"ClipTopLeftRadiusX");
                for (auto key : { L"ClipTopLeftRadiusY", L"ClipTopRightRadiusX", L"ClipTopRightRadiusY",
                    L"ClipBottomLeftRadiusX", L"ClipBottomLeftRadiusY", L"ClipBottomRightRadiusX", L"ClipBottomRightRadiusY" })
                    CHECK(number(clip, key) == layer.cornerRadius);
                auto grid = nodeMask.SelectSingleNode(L"Mask/NineGridBrush").as<XmlElement>();
                layer.hollow = grid.GetAttribute(L"isCenterHollow") == L"True";
                layer.border = { number(grid, L"LeftInset"), number(grid, L"TopInset"),
                    number(grid, L"RightInset"), number(grid, L"BottomInset") };
                colorNode = nodeMask.SelectSingleNode(L"Source/ColorBrush");
            }
            auto color = colorNode.as<XmlElement>().GetAttribute(L"Color");
            auto& [red, green, blue, alpha] = layer.rgba;
            alpha = 1.0;
            if (color.starts_with(L"rgb "))
                CHECK(swscanf_s(color.c_str(), L"rgb {%lf, %lf, %lf}", &red, &green, &blue) == 3);
            else
                CHECK(swscanf_s(color.c_str(), L"Argb {%lf, %lf, %lf, %lf}", &alpha, &red, &green, &blue) == 4);
            alpha *= number(sprite, L"Opacity", 1.0);
            layers.push_back(layer);
        }
        CHECK(!layers.empty());
        CHECK(layers.front().bounds.Width == frame.width && layers.front().bounds.Height == frame.height);
        CHECK(frame.pixels.size() == size_t(frame.width) * frame.height);

        auto contains = [](Rect rect, double x, double y)
        {
            return x >= rect.X && y >= rect.Y && x < rect.X + rect.Width && y < rect.Y + rect.Height;
        };
        // Legacy SpriteVisual, rectangular clip and nine-grid mask cover these fixtures.
        // Compare premultiplied pixels away from the rounded antialiasing boundary.
        for (int row = 0; row < frame.height; ++row)
        {
            for (int column = 0; column < frame.width; ++column)
            {
                double x = column + 0.5;
                double y = row + 0.5;
                std::array<double, 4> expected{};
                bool antialiased = false;
                for (auto const& layer : layers)
                {
                    if (!contains(layer.clip, x, y)) continue;
                    auto [left, top, width, height] = layer.bounds;
                    auto radius = layer.cornerRadius;
                    if (radius)
                    {
                        auto dx = x - std::clamp(x, left + radius, left + width - radius);
                        auto dy = y - std::clamp(y, top + radius, top + height - radius);
                        auto distance = std::hypot(dx, dy);
                        if (std::abs(distance - radius) < 1.0)
                        {
                            antialiased = true;
                            break;
                        }
                        if (distance > radius) continue;
                    }
                    if (layer.hollow && contains({
                        left + float(layer.border.Left), top + float(layer.border.Top),
                        width - float(layer.border.Left + layer.border.Right),
                        height - float(layer.border.Top + layer.border.Bottom) }, x, y))
                        continue;

                    auto alpha = layer.rgba[3];
                    for (size_t index = 0; index < 3; ++index)
                        expected[index] = layer.rgba[index] * alpha + expected[index] * (1 - alpha);
                    expected[3] = alpha + expected[3] * (1 - alpha);
                }
                if (antialiased) continue;

                uint32_t actual = frame.pixels[size_t(row) * frame.width + column];
                for (unsigned index = 0; index < expected.size(); ++index)
                {
                    constexpr unsigned shifts[]{ 16, 8, 0, 24 };
                    int channel = int((actual >> shifts[index]) & 0xff);
                    int target = int(std::lround(expected[index] * 255));
                    if (std::abs(channel - target) > 2)
                    {
                        std::fprintf(stderr, "%s pixel (%d, %d), channel %u: expected %d, got %d\n",
                            path.c_str(), column, row, index, target, channel);
                        CHECK(false);
                    }
                }
            }
        }
    }

    void stack_panel_rendering_tests(auto const& run)
    {
        run(L"stack-panel-spacing", []
        {
            auto panel = ui::Markup::XamlReader::Load(LR"(
                <StackPanel xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
                            Background="Yellow" Spacing="10" HorizontalAlignment="Center"
                            VerticalAlignment="Center" Orientation="Vertical">
                    <Border Opacity="0.5" Height="50" Width="50" Background="Red" />
                    <Border Opacity="0.5" Height="50" Width="50" Background="Blue" />
                    <Border Opacity="0.5" Height="50" Width="50" Background="Green" />
                    <Border Opacity="0.5" Height="50" Width="50" Background="Black" Visibility="Collapsed" />
                    <Border Opacity="0.5" Height="50" Width="50" Background="Red" />
                    <Border Opacity="0.5" Height="50" Width="50" Background="Blue" />
                    <Border Opacity="0.5" Height="50" Width="50" Background="Green" />
                </StackPanel>)").as<controls::StackPanel>();
            controls::Grid root;
            root.Background(media::SolidColorBrush(winrt::Microsoft::UI::Colors::Purple()));
            root.Children().Append(panel);
            Host host({ 400, 400 });
            host.content(root);

            constexpr char prefix[] = "Controls_StackPanel_StackPanelIntegrationTests_ValidateSpacing.";
            host.render();
            verify_stack_rendering(host.frame, std::string(prefix) + "1");
            panel.Spacing(-10);
            host.render();
            verify_stack_rendering(host.frame, std::string(prefix) + "2");
            panel.Spacing(10);
            panel.Orientation(controls::Orientation::Horizontal);
            host.render();
            verify_stack_rendering(host.frame, std::string(prefix) + "3");
            panel.Spacing(-10);
            host.render();
            verify_stack_rendering(host.frame, std::string(prefix) + "4");
        });
        run(L"stack-panel-border-chrome", []
        {
            auto panel = ui::Markup::XamlReader::Load(LR"(
                <StackPanel xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
                            VerticalAlignment="Top" HorizontalAlignment="Left" Background="Green"
                            BorderThickness="20" BorderBrush="Yellow" CornerRadius="5" Padding="10">
                    <Rectangle Margin="5" Width="90" Height="40" Fill="Red" />
                    <Rectangle Margin="5" Width="90" Height="40" Fill="Red" />
                    <Rectangle Margin="5" Width="90" Height="40" Fill="Red" />
                    <Rectangle Margin="5" Width="90" Height="40" Fill="Red" />
                    <Rectangle Margin="5" Width="90" Height="40" Fill="Red" />
                </StackPanel>)").as<controls::StackPanel>();
            Host host({ 600, 600 });
            host.content(panel);
            host.render();
            verify_stack_rendering(host.frame, "Controls_StackPanel_StackPanelIntegrationTests_VerifyBorderChrome");
        });
        run(L"stack-panel-content-clipping", []
        {
            auto root = ui::Markup::XamlReader::Load(LR"(
                <Grid xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
                      xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml">
                    <StackPanel x:Name="stackPanel" Width="100" Height="200" Background="Purple">
                        <Rectangle x:Name="rectangle1" MinWidth="200" Width="400" Height="12" Fill="Orange" />
                        <Rectangle x:Name="rectangle2" MinWidth="200" Width="400" Height="12" Fill="Orange" />
                        <Rectangle x:Name="rectangle3" MinWidth="200" Width="400" Height="12" Fill="Orange" />
                    </StackPanel>
                </Grid>)").as<controls::Grid>();
            auto panel = root.FindName(L"stackPanel").as<controls::StackPanel>();
            auto first = root.FindName(L"rectangle1").as<ui::Shapes::Rectangle>();
            auto second = root.FindName(L"rectangle2").as<ui::Shapes::Rectangle>();
            auto third = root.FindName(L"rectangle3").as<ui::Shapes::Rectangle>();

            Host host({ 400, 400 });
            host.content(root);
            host.render();
            CHECK(panel.Children().GetAt(1) == second);
            panel.Children().RemoveAt(1);
            panel.Children().InsertAt(0, second);
            host.render();
            CHECK(panel.Children().GetAt(0) == second &&
                panel.Children().GetAt(1) == first && panel.Children().GetAt(2) == third);
            verify_stack_rendering(host.frame, "Controls_StackPanel_StackPanelIntegrationTests_VerifyContentClipping");
        });
    }

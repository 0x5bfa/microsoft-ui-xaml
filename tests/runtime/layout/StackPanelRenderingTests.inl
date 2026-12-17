// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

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
            verify_layout_rendering(host.frame, "stackpanel", std::string(prefix) + "1");
            panel.Spacing(-10);
            host.render();
            verify_layout_rendering(host.frame, "stackpanel", std::string(prefix) + "2");
            panel.Spacing(10);
            panel.Orientation(controls::Orientation::Horizontal);
            host.render();
            verify_layout_rendering(host.frame, "stackpanel", std::string(prefix) + "3");
            panel.Spacing(-10);
            host.render();
            verify_layout_rendering(host.frame, "stackpanel", std::string(prefix) + "4");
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
            verify_layout_rendering(host.frame, "stackpanel", "Controls_StackPanel_StackPanelIntegrationTests_VerifyBorderChrome");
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
            verify_layout_rendering(host.frame, "stackpanel", "Controls_StackPanel_StackPanelIntegrationTests_VerifyContentClipping");
        });
    }

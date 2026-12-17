// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_COMMANDBAR)
    Object CommandBarOverflowPresenter::initial(Property const& key)
    {
        if (&key == &IsTabStopDescriptor) return box_value(false);
        return ItemsControl::initial(key);
    }

    Xaml::UIElement CommandBarOverflowPresenter::default_content()
    {
        Media::Brush brush{ nullptr };
        if (auto value = resource(L"CommandBarOverflowPresenterBackground")) brush = value->try_as<Media::Brush>();
        if (!brush)
        {
            using Color = winrt::Windows::UI::Color;
            brush = Media::SolidColorBrush(ActualTheme() == Xaml::ElementTheme::Dark ?
                Color{ 255, 32, 32, 32 } : Color{ 255, 255, 255, 255 });
        }
        update(BackgroundDescriptor, Source::Inherited, brush);
        Controls::ScrollViewer scroll;
        scroll.Name(L"ScrollViewer");
        scroll.IsTabStop(false);
        scroll.HorizontalScrollMode(Controls::ScrollMode::Disabled);
        scroll.VerticalScrollBarVisibility(Controls::ScrollBarVisibility::Auto);
        scroll.Content(ItemsControl::default_content());
        scroll.ApplyTemplate();
        get_self<Xaml::implementation::FrameworkElement>(scroll.as<Element>())->scopeRoot = true;
        return scroll;
    }

    void CommandBarOverflowPresenter::display_mode(bool full, bool up)
    {
        if (fullWidth == full && openUp == up) return;
        fullWidth = full;
        openUp = up;
        update_state(false);
    }

    void CommandBarOverflowPresenter::update_state(bool transitions)
    {
        go_to_state(!fullWidth ? L"DisplayModeDefault" : openUp ? L"FullWidthOpenUp" : L"FullWidthOpenDown", transitions);
    }

    void CommandBarOverflowPresenter::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (auto owner = bar.get(); owner && !args.Handled() && get_self<CommandBar>(owner)->navigate(args.Key(), true))
            args.Handled(true);
    }
#else
#include "Controls.CommandBarOverflowPresenter.factory.g.inl"
#endif

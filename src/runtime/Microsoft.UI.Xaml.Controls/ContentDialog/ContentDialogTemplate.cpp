// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialog.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ProgressBar/ProgressBrushes.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/CommandBindings.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Kind = ContentDialogButton;
        constexpr Kind kinds[]{ Kind::Primary, Kind::Secondary, Kind::Close };
        constexpr wchar_t const* names[]{ L"PrimaryButton", L"SecondaryButton", L"CloseButton" };
        constexpr wchar_t const* visibilityStates[]{
            L"NoneVisible", L"PrimaryVisible", L"SecondaryVisible", L"PrimaryAndSecondaryVisible",
            L"CloseVisible", L"PrimaryAndCloseVisible", L"SecondaryAndCloseVisible", L"AllVisible"
        };
        constexpr wchar_t const* defaultStates[]{
            L"NoDefaultButton", L"PrimaryAsDefaultButton", L"SecondaryAsDefaultButton", L"CloseAsDefaultButton"
        };
        using AP = Automation::AutomationProperties;
    }

    ContentDialog::ContentDialog()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::ContentDialog>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(BorderThicknessDescriptor, box_value(Xaml::Thickness{ 1, 1, 1, 1 }));
        initialize(CornerRadiusDescriptor, box_value(Xaml::CornerRadius{ 8, 8, 8, 8 }));
        auto automationChanged = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto dialog = weak.get()) dialog->update_automation();
        };
        RegisterPropertyChangedCallback(AP::NameProperty(), automationChanged);
        RegisterPropertyChangedCallback(AP::AutomationIdProperty(), automationChanged);
    }

    void ContentDialog::update_brushes()
    {
        ProgressBrushes brushes(*this);
        brushes.set(ForegroundDescriptor, L"ContentDialogForeground", { 228, 0, 0, 0 }, { 255, 255, 255, 255 });
        brushes.set(BackgroundDescriptor, L"ContentDialogBackground", { 255, 243, 243, 243 }, { 255, 32, 32, 32 });
        brushes.set(BorderBrushDescriptor, L"ContentDialogBorderBrush", { 15, 0, 0, 0 }, { 51, 0, 0, 0 });
    }

    ContentDialog::Visual ContentDialog::default_content()
    {
        update_brushes();
        auto number = [&](hstring const& name, double fallback)
        {
            auto value = resource(name);
            return value ? unbox_value_or<double>(*value, fallback) : fallback;
        };

        Controls::Border outer, card;
        outer.Name(L"Container");
        get_self<Xaml::implementation::FrameworkElement>(outer.as<Element>())->scopeRoot = true;
        Controls::Grid root;
        root.Name(L"LayoutRoot");
        outer.Child(root);
        card.Name(L"BackgroundElement");
        card.MinWidth(number(L"ContentDialogMinWidth", 320));
        card.MaxWidth(number(L"ContentDialogMaxWidth", 548));
        card.MinHeight(number(L"ContentDialogMinHeight", 184));
        card.MaxHeight(number(L"ContentDialogMaxHeight", 756));
        card.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
        card.VerticalAlignment(Xaml::VerticalAlignment::Center);
        card.TabFocusNavigation(Input::KeyboardNavigationMode::Cycle);
        template_binding(card, Controls::Border::BackgroundProperty(), BackgroundProperty());
        template_binding(card, Controls::Border::BorderBrushProperty(), BorderBrushProperty());
        template_binding(card, Controls::Border::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(card, Controls::Border::CornerRadiusProperty(), CornerRadiusProperty());
        root.Children().Append(card);

        Controls::Grid surface;
        card.Child(surface);
        for (auto unit : { GridUnitType::Star, GridUnitType::Auto })
        {
            Controls::RowDefinition row;
            row.Height({ 1, unit });
            surface.RowDefinitions().Append(row);
        }
        Controls::ScrollViewer viewer;
        viewer.Name(L"ContentScrollViewer");
        viewer.IsTabStop(false);
        viewer.HorizontalScrollBarVisibility(ScrollBarVisibility::Disabled);
        viewer.VerticalScrollBarVisibility(ScrollBarVisibility::Auto);
        viewer.ZoomMode(Controls::ZoomMode::Disabled);
        Controls::StackPanel panel;
        panel.Margin({ 24, 24, 24, 24 });
        Controls::ContentControl heading;
        heading.Name(L"Title");
        heading.IsTabStop(false);
        heading.FontSize(20);
        heading.Margin({ 0, 0, 0, 12 });
        template_binding(heading, ForegroundProperty(), ForegroundProperty());
        template_binding(heading, ContentTemplateProperty(), TitleTemplateProperty());
        template_binding(heading, ContentProperty(), TitleProperty());
        panel.Children().Append(heading);
        Controls::ContentPresenter presenter;
        presenter.Name(L"Content");
        presenter.TextWrapping(Xaml::TextWrapping::Wrap);
        template_binding(presenter, Controls::ContentPresenter::ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentTemplateSelectorProperty(), ContentTemplateSelectorProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentProperty(), ContentProperty());
        template_binding(presenter, Controls::ContentPresenter::ForegroundProperty(), ForegroundProperty());
        template_binding(presenter, Controls::ContentPresenter::PaddingProperty(), PaddingProperty());
        panel.Children().Append(presenter);
        viewer.Content(panel);
        surface.Children().Append(viewer);

        Controls::Grid buttons;
        buttons.Name(L"CommandSpace");
        buttons.Padding({ 24, 0, 24, 24 });
        buttons.ColumnSpacing(8);
        Controls::Grid::SetRow(buttons, 1);
        surface.Children().Append(buttons);
        Identifier texts[]{ PrimaryButtonTextProperty(), SecondaryButtonTextProperty(), CloseButtonTextProperty() };
        Identifier styles[]{ PrimaryButtonStyleProperty(), SecondaryButtonStyleProperty(), CloseButtonStyleProperty() };
        for (int i = 0; i < 3; ++i)
        {
            Controls::Button action;
            action.Name(names[i]);
            action.MinHeight(32);
            action.HorizontalAlignment(Xaml::HorizontalAlignment::Stretch);
            action.HorizontalContentAlignment(Xaml::HorizontalAlignment::Center);
            template_binding(action, ContentProperty(), texts[i]);
            template_binding(action, StyleProperty(), styles[i]);
            if (i < 2) template_binding(action, IsEnabledProperty(), i ? IsSecondaryButtonEnabledProperty() : IsPrimaryButtonEnabledProperty());
            buttons.Children().Append(action);
        }
        return outer;
    }

    void ContentDialog::OnApplyTemplate()
    {
        ContentControl::OnApplyTemplate();
        container = GetTemplateChild(L"Container").try_as<Controls::Border>();
        auto root = GetTemplateChild(L"LayoutRoot").try_as<Element>();
        if (!root) root = visual.get().try_as<Element>();
        layout = root;
        background = GetTemplateChild(L"BackgroundElement").try_as<Element>();
        title = GetTemplateChild(L"Title").try_as<Element>();
        body = GetTemplateChild(L"Content").try_as<Element>();
        commands = GetTemplateChild(L"CommandSpace").try_as<Controls::Grid>();
        for (int i = 0; i < 3; ++i)
        {
            auto& part = parts[i];
            part.click.revoke();
            auto action = GetTemplateChild(names[i]).try_as<ButtonPart>();
            part.button = action;
            if (!action) continue;
            auto kind = kinds[i];
            part.click = action.Click(auto_revoke, [weak = get_weak(), kind](auto const&, auto const&)
            {
                if (auto dialog = weak.get()) dialog->click(kind);
            });
            mux::runtime::commanding::update_bindings(action, nullptr, command(kind), nullptr);
        }
        keyDown.revoke();
        keyUp.revoke();
        processing.revoke();
        gotFocus.revoke();
        lostFocus.revoke();
        if (!root) return;
        keyDown = root.KeyDown(auto_revoke, [weak = get_weak()](auto const&, Input::KeyRoutedEventArgs const& args)
        {
            if (args.Handled() || args.OriginalKey() == Key::GamepadB) return;
            if (auto dialog = weak.get(); dialog && dialog->handle_key(args.Key(), Modifiers::None)) args.Handled(true);
        });
        keyUp = root.KeyUp(auto_revoke, [weak = get_weak()](auto const&, Input::KeyRoutedEventArgs const& args)
        {
            if (args.Handled() || args.OriginalKey() != Key::GamepadB) return;
            if (auto dialog = weak.get(); dialog && dialog->handle_key(Key::GamepadB, Modifiers::None)) args.Handled(true);
        });
        processing = root.ProcessKeyboardAccelerators(auto_revoke,
            [weak = get_weak()](auto const&, Input::ProcessKeyboardAcceleratorEventArgs const& args)
        {
            if (auto dialog = weak.get()) dialog->accelerators(args);
        });
        auto refresh = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto dialog = weak.get(); dialog && dialog->visible) dialog->update_buttons(true);
        };
        gotFocus = root.GotFocus(auto_revoke, refresh);
        lostFocus = root.LostFocus(auto_revoke, refresh);
    }

    ContentDialog::ButtonPart ContentDialog::button(ButtonKind kind)
    {
        auto index = int(kind) - 1;
        return index >= 0 && index < 3 ? parts[index].button.get() : nullptr;
    }

    Input::ICommand ContentDialog::command(ButtonKind kind)
    {
        if (kind == Kind::Primary) return PrimaryButtonCommand();
        if (kind == Kind::Secondary) return SecondaryButtonCommand();
        return CloseButtonCommand();
    }

    ContentDialog::Object ContentDialog::parameter(ButtonKind kind)
    {
        if (kind == Kind::Primary) return PrimaryButtonCommandParameter();
        if (kind == Kind::Secondary) return SecondaryButtonCommandParameter();
        return CloseButtonCommandParameter();
    }

    void ContentDialog::command_changed(ButtonKind kind, Object const& old, Object const& next)
    {
        auto property = kind == Kind::Primary ? PrimaryButtonTextProperty() :
            kind == Kind::Secondary ? SecondaryButtonTextProperty() : CloseButtonTextProperty();
        if (auto expression = GetBindingExpression(property); expression && old && expression.ParentBinding().Source() == old)
            ClearValue(property);
        if (auto source = next.try_as<Input::XamlUICommand>())
        {
            auto local = ReadLocalValue(property);
            if (!local || local == mux::runtime::unset_value() || unbox_value_or<hstring>(local, hstring{}).empty())
            {
                Data::Binding binding;
                binding.Source(source);
                binding.Path(Xaml::PropertyPath(L"Label"));
                binding.Mode(Data::BindingMode::OneWay);
                SetBinding(property, binding);
            }
        }
        if (auto action = button(kind)) mux::runtime::commanding::update_bindings(action, old, next, nullptr);
    }

    void ContentDialog::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor && ending && pending) finish(pending->result);
        // The built-in layout has a persistent presenter. Replacing the
        // entire template here would detach the buttons during a deferral.
        if (applied && !Template() && (&key == &ContentDescriptor || &key == &ContentTemplateDescriptor ||
            &key == &ContentTemplateSelectorDescriptor))
        {
            Control::replaced(key, old, next);
            if (&key == &ContentDescriptor)
            {
                overridable().OnContentChanged(old, next);
                if (!Title()) update_automation();
            }
            else if (&key == &ContentTemplateDescriptor)
                overridable().OnContentTemplateChanged(old.try_as<Xaml::DataTemplate>(), next.try_as<Xaml::DataTemplate>());
            else overridable().OnContentTemplateSelectorChanged(old.try_as<Controls::DataTemplateSelector>(),
                next.try_as<Controls::DataTemplateSelector>());
            return;
        }
        ContentControl::replaced(key, old, next);
        if (&key == &PrimaryButtonCommandDescriptor) command_changed(Kind::Primary, old, next);
        if (&key == &SecondaryButtonCommandDescriptor) command_changed(Kind::Secondary, old, next);
        if (&key == &CloseButtonCommandDescriptor) command_changed(Kind::Close, old, next);
        if (&key == &TitleDescriptor || (&key == &ContentDescriptor && !Title())) update_automation();
        if (auto layer = popup.get())
        {
            if (&key == &DataContextDescriptor && transplanted) layer.DataContext(next);
            if (&key == &FlowDirectionDescriptor) layer.FlowDirection(FlowDirection());
            if (&key == &ActualThemeDescriptor) layer.RequestedTheme(ActualTheme());
        }
        if (!applied) return;
        if (&key == &ActualThemeDescriptor && !Template()) update_brushes();
        if (&key == &TitleDescriptor || &key == &TitleTemplateDescriptor || &key == &FullSizeDesiredDescriptor ||
            &key == &PrimaryButtonTextDescriptor || &key == &SecondaryButtonTextDescriptor ||
            &key == &CloseButtonTextDescriptor || &key == &DefaultButtonDescriptor) update_state(true);
    }

    void ContentDialog::update_buttons(bool transitions)
    {
        bool show[]{ !PrimaryButtonText().empty(), !SecondaryButtonText().empty(), !CloseButtonText().empty() };
        int mask = int(show[0]) + 2 * int(show[1]) + 4 * int(show[2]);
        auto primary = DefaultButton();
        auto focus = host() ? host()->focused.get() : Visual{ nullptr };
        for (int i = 0; i < 3; ++i)
            if (focus && parts[i].button.get() == focus && kinds[i] != primary) primary = Kind::None;

        if (Template())
        {
            go_to_state(visibilityStates[mask], transitions);
            go_to_state(defaultStates[button(primary) ? int(primary) : 0], transitions);
            return;
        }
        auto space = commands.get();
        if (!space) return;
        space.Visibility(mask ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        int count = std::max(2, int(show[0]) + int(show[1]) + int(show[2]));
        auto columns = space.ColumnDefinitions();
        while (int(columns.Size()) > count) columns.RemoveAtEnd();
        while (int(columns.Size()) < count) columns.Append(Controls::ColumnDefinition{});
        int column = (mask == 1 || mask == 2 || mask == 4) ? 1 : 0;
        bool dark = ActualTheme() == Xaml::ElementTheme::Dark;
        using Color = winrt::Windows::UI::Color;
        for (int i = 0; i < 3; ++i)
        {
            auto action = parts[i].button.get();
            if (!action) continue;
            action.Visibility(show[i] ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            action.IsTabStop(visible && show[i]);
            if (show[i]) Controls::Grid::SetColumn(action, column++);
            if (action.Template() || action.Style()) continue;
            bool accent = primary == kinds[i];
            auto color = accent ? Color{ 255, 0, 95, 184 } : dark ? Color{ 255, 60, 60, 60 } : Color{ 255, 255, 255, 255 };
            node(action).update(BackgroundDescriptor, Source::Inherited, Media::SolidColorBrush(color));
            node(action).update(ForegroundDescriptor, Source::Inherited, Media::SolidColorBrush(
                accent || dark ? Color{ 255, 255, 255, 255 } : Color{ 228, 0, 0, 0 }));
        }
    }

    void ContentDialog::update_state(bool transitions)
    {
        if (!applied) return;
        if (auto heading = title.get()) heading.Visibility(Title() || TitleTemplate() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        update_buttons(transitions);
        auto state = !visible || ending ? L"DialogHidden" : inPlace ? L"DialogShowing" : L"DialogShowingWithoutSmokeLayer";
        if (!Template() || !go_to_state(state, transitions))
        {
            stateChanged.revoke();
            if (auto root = layout.get()) root.Visibility(visible && !ending ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        if (Template()) go_to_state(FullSizeDesired() ? L"FullDialogSizing" : L"DefaultDialogSizing", transitions);
        else if (auto card = background.get())
            card.VerticalAlignment(FullSizeDesired() ? Xaml::VerticalAlignment::Stretch : Xaml::VerticalAlignment::Center);
    }

    ContentDialog::Size ContentDialog::MeasureOverride(Size const& size)
    {
        return visible && !transplanted ? ContentControl::MeasureOverride(size) : Size{};
    }

    ContentDialog::Size ContentDialog::ArrangeOverride(Size const& size)
    {
        return visible && !transplanted ? ContentControl::ArrangeOverride(size) : Size{};
    }

    void ContentDialog::paint(Surface& surface, Rect const& area, double opacity)
    {
        // The template's BackgroundElement owns the chrome. Only the built-in
        // in-place presentation needs a smoke layer here.
        if (!visible || !inPlace || Template()) return;
        Media::Brush brush{ nullptr };
        if (auto value = resource(L"ContentDialogSmokeFill")) brush = value->try_as<Media::Brush>();
        if (!brush) brush = Media::SolidColorBrush(winrt::Windows::UI::Color{ 82, 0, 0, 0 });
        surface.fill(area, brush, opacity);
    }
}

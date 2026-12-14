// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ComboBox/ComboBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ComboBoxItem/ComboBoxItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Visible = Xaml::Visibility;

    ComboBox::Visual ComboBox::default_content()
    {
        update(PaddingDescriptor, Source::Inherited, box_value(Xaml::Thickness{ 12, 5, 0, 7 }));
        update(MaxDropDownHeightDescriptor, Source::Inherited, box_value(504.));
        Controls::StackPanel layout;
        get_self<Xaml::implementation::FrameworkElement>(layout.as<Element>())->scopeRoot = true;
        headerLayout = layout;
        Controls::ContentPresenter header;
        header.Name(L"HeaderContentPresenter");
        layout.Children().Append(header);
        Controls::StackPanel body;
        Controls::Grid face;
        Controls::ContentPresenter label;
        label.Name(L"ContentPresenter");
        label.Margin({ 0, 0, 28, 0 });
        label.VerticalAlignment(Xaml::VerticalAlignment::Center);
        face.Children().Append(label);
        // Use the editor's normal input, selection and IME paths when present.
        if (auto factory = try_get_activation_factory<Controls::TextBox, Controls::ITextBoxFactory>())
        {
            Object inner{ nullptr };
            auto text = factory.CreateInstance(nullptr, inner);
            text.Name(L"EditableText");
            text.Margin({ 0, 0, 28, 0 });
            face.Children().Append(text);
        }
        Controls::TextBlock glyph;
        glyph.Name(L"DropDownGlyph");
        glyph.Text(L"\x2304");
        glyph.Width(28);
        glyph.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        glyph.VerticalAlignment(Xaml::VerticalAlignment::Center);
        face.Children().Append(glyph);
        body.Children().Append(face);
        Controls::ContentPresenter description;
        description.Name(L"DescriptionPresenter");
        body.Children().Append(description);
        layout.Children().Append(body);
        return layout;
    }

    void ComboBox::OnApplyTemplate()
    {
        content = GetTemplateChild(L"ContentPresenter").try_as<Controls::ContentPresenter>();
        editor = GetTemplateChild(L"EditableText").try_as<Controls::TextBox>();
        popup = GetTemplateChild(L"Popup").try_as<Popup>();
        popupBorder = GetTemplateChild(L"PopupBorder").try_as<Controls::Border>();
        dismissLayer = GetTemplateChild(L"OutsidePopup").try_as<Visual>();
        Controls::ScrollViewer viewer{ nullptr };
        if (auto part = popup.get())
        {
            viewer = GetTemplateChild(L"ScrollViewer").try_as<Controls::ScrollViewer>();
            if (!viewer)
                if (auto child = part.Child().try_as<Element>())
                    viewer = child.FindName(L"ScrollViewer").try_as<Controls::ScrollViewer>();
        }
        if (!viewer) viewer = Controls::ScrollViewer{};
        scroller.set(viewer);
        // A popup has its own routed-event root. Forward only unhandled input.
        viewerKey = viewer.KeyDown([weak = get_weak()](auto const&, KeyArgs const& args)
        {
            if (auto owner = weak.get()) owner->OnKeyDown(args);
        });
        viewerCharacter = viewer.CharacterReceived([weak = get_weak()](auto const&, CharacterArgs const& args)
        {
            if (auto owner = weak.get()) owner->OnCharacterReceived(args);
        });
        if (auto text = editor.get())
        {
            editorChanged = text.TextChanged([weak = get_weak()](auto const& sender, auto const&)
            {
                auto owner = weak.get();
                if (!owner || owner->writingText || !owner->IsEditable()) return;
                auto value = sender.template as<Controls::TextBox>().Text();
                if (value != owner->Text()) owner->edited(value, value.size() < owner->Text().size());
            });
            editorKey = text.PreviewKeyDown([weak = get_weak()](auto const&, KeyArgs const& args)
            {
                if (auto owner = weak.get())
                {
                    using mux::runtime::Key;
                    auto key = args.Key();
                    if (key == Key::Up || key == Key::Down || key == Key::Enter || key == Key::Escape)
                        owner->OnKeyDown(args);
                }
            });
        }
        update_parts();
        update_content();
    }

    void ComboBox::update_parts()
    {
        if (!applied) return;
        auto visible = [](bool value) { return value ? Visible::Visible : Visible::Collapsed; };
        if (auto header = GetTemplateChild(L"HeaderContentPresenter").try_as<Controls::ContentPresenter>())
        {
            header.ContentTemplate(HeaderTemplate());
            header.Content(Header());
            header.Visibility(visible(Header() || HeaderTemplate()));
        }
        if (auto description = GetTemplateChild(L"DescriptionPresenter").try_as<Controls::ContentPresenter>())
        {
            description.Content(Description());
            description.Visibility(visible(!!Description()));
        }
        if (auto text = editor.get())
        {
            text.Visibility(visible(IsEditable()));
            text.IsTabStop(IsEditable());
            if (auto style = TextBoxStyle()) text.Style(style);
            else text.ClearValue(Xaml::FrameworkElement::StyleProperty());
            text.PlaceholderText(PlaceholderText());
            if (auto brush = PlaceholderForeground()) text.PlaceholderForeground(brush);
            if (text.Text() != Text()) set_text(Text(), Text().size());
        }
        if (auto label = content.get()) label.Visibility(visible(!IsEditable() || !editor.get()));
#ifdef MUX_PRERELEASE
        if (auto layout = headerLayout.get())
            layout.Orientation(HeaderPlacement() == Controls::ControlHeaderPlacement::Left ?
                Controls::Orientation::Horizontal : Controls::Orientation::Vertical);
#endif
        update_corners();
    }

    void ComboBox::restore_content()
    {
        if (auto source = swapped.get())
        {
            swapped = {};
            auto item = selectionContent.get();
            if (auto label = content.get(); label && label.Content() == item) label.Content(nullptr);
            if (!source.Content()) source.Content(item);
        }
    }

    void ComboBox::update_content()
    {
        if (updatingContent) return;
        updatingContent = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ updatingContent };
        restore_content();
        auto label = content.get();
        if (label)
        {
            label.Content(nullptr);
            label.ContentTemplate(nullptr);
            label.ContentTemplateSelector(nullptr);
        }
        Object value{ nullptr };
        Xaml::DataTemplate blueprint{ nullptr };
        if (!IsDropDownOpen())
        {
            auto item = SelectedItem();
            auto index = SelectedIndex();
            auto row = ContainerFromIndex(index).try_as<Controls::ComboBoxItem>();
            if (!row || ItemFromContainer(row) != item) row = item.try_as<Controls::ComboBoxItem>();
            if (row)
            {
                value = row.Content();
                blueprint = row.ContentTemplate();
                if (!blueprint)
                    if (auto choose = row.ContentTemplateSelector()) blueprint = choose.SelectTemplate(value, row);
                // A UIElement can have only one parent. Move it back before opening or recycling.
                if (label && !IsEditable() && value.try_as<Visual>())
                {
                    row.Content(nullptr);
                    swapped = row;
                }
            }
            else if (item)
            {
                value = index < 0 ? item : mux::runtime::item_value(item, DisplayMemberPath());
                if (index >= 0)
                {
                    blueprint = ItemTemplate();
                    if (!blueprint)
                        if (auto choose = ItemTemplateSelector()) blueprint = choose.SelectTemplate(value, self());
                }
            }
        }
        selectionContent.set(value);
        selectionTemplate.set(blueprint);
        if (!label) return;
        if (IsEditable() && editor.get()) return;
        if (IsEditable() && !Text().empty()) label.Content(box_value(Text()));
        else if (value)
        {
            label.ContentTemplate(blueprint);
            label.Content(value);
        }
        else if (!IsDropDownOpen() && !PlaceholderText().empty())
        {
            Controls::TextBlock placeholder;
            placeholder.Name(L"PlaceholderTextBlock");
            placeholder.Text(PlaceholderText());
            if (auto brush = PlaceholderForeground()) placeholder.Foreground(brush);
            label.Content(placeholder);
        }
    }

    void ComboBox::update_state(bool transitions)
    {
        highlightedBox = IsDropDownOpen() && (active || showing);
        if (!Template()) return;
        auto control = self().as<Controls::Control>();
        auto state = [&](wchar_t const* name) { Xaml::VisualStateManager::GoToState(control, name, transitions); };
        if (IsEditable())
        {
            auto edit = editor.get();
            bool focused = edit ? edit.FocusState() != Xaml::FocusState::Unfocused : active;
            state(pressed ? (focused ? L"TextBoxFocusedOverlayPressed" : L"TextBoxOverlayPressed") :
                pointerOver ? (focused ? L"TextBoxFocusedOverlayPointerOver" : L"TextBoxOverlayPointerOver") :
                focused ? L"TextBoxFocused" : L"TextBoxUnfocused");
        }
        state(!IsEnabled() ? L"Disabled" : highlightedBox ? L"Highlighted" :
            pressed ? L"Pressed" : pointerOver ? L"PointerOver" : L"Normal");
        state(!IsEnabled() || (!active && !showing) ? L"Unfocused" : IsDropDownOpen() ? L"FocusedDropDown" :
            FocusState() == Xaml::FocusState::Pointer ? L"PointerFocused" : pressed ? L"FocusedPressed" : L"Focused");
        state(L"Full");
        state(IsDropDownOpen() ? L"Opened" : L"Closed");
#ifdef MUX_PRERELEASE
        state(HeaderPlacement() == Controls::ControlHeaderPlacement::Left ? L"LeftHeader" : L"TopHeader");
#endif
    }

    void ComboBoxItem::OnPointerEntered(Input::PointerRoutedEventArgs const& args)
    {
        touch = args.GetCurrentPoint(self()).PointerDeviceType() == UI::Input::PointerDeviceType::Touch;
        SelectorItem::OnPointerEntered(args);
    }

    void ComboBoxItem::update_state(bool transitions)
    {
        SelectorItem::update_state(transitions);
        if (!Template()) return;
        auto control = self().as<Controls::Control>();
        if (!touch || !Xaml::VisualStateManager::GoToState(control, L"TouchInputMode", transitions))
            Xaml::VisualStateManager::GoToState(control, L"InputModeDefault", transitions);
    }
}

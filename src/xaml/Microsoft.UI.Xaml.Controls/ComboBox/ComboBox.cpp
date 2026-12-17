// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_COMBOBOXINPUT)
    hstring ComboBox::display_text(Object const& item)
    {
        if (!item) return {};
        auto value = item;
        if (auto row = item.try_as<Controls::ComboBoxItem>())
            value = row == swapped.get() ? selectionContent.get() : row.Content();
        else if (!DisplayMemberPath().empty() && !item.try_as<hstring>())
            value = mux::runtime::item_value(item, DisplayMemberPath());
        if (auto text = value.try_as<Controls::TextBlock>()) return text.Text();
        return mux::runtime::item_text(value);
    }

    int32_t ComboBox::search(hstring const& text, int32_t start, bool exact)
    {
        if (text.empty()) return -1;
        auto items = Items();
        auto count = int32_t(items.Size());
        for (int32_t i = 0; i < count; ++i)
        {
            auto index = (start + i) % count;
            auto label = display_text(items.GetAt(index));
            auto source = std::wstring_view(label);
            while (!source.empty() && source.front() == L' ') source.remove_prefix(1);
            if (exact)
            {
                if (source.size() == text.size() && _wcsicmp(source.data(), text.c_str()) == 0) return index;
            }
            else if (text.size() <= source.size() && FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,
                FIND_STARTSWITH | NORM_IGNORECASE | NORM_IGNOREKANATYPE | NORM_IGNOREWIDTH |
                NORM_LINGUISTIC_CASING | LINGUISTIC_IGNOREDIACRITIC, source.data(), int(source.size()),
                text.c_str(), int(text.size()), nullptr, nullptr, nullptr, 0) >= 0) return index;
        }
        return -1;
    }

    void ComboBox::set_text(hstring const& value, uint32_t start)
    {
        if (writingText) return;
        writingText = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ writingText };
        caret = std::min(start, value.size());
        selectedLength = value.size() - caret;
        if (Text() != value) Text(value);
        if (auto text = editor.get())
        {
            if (text.Text() != value) text.Text(value);
            text.Select(int32_t(caret), int32_t(selectedLength));
        }
    }

    void ComboBox::remember_selection()
    {
        if (saved) return;
        originalIndex = SelectedIndex();
        originalItem.set(SelectedItem());
        originalText = Text();
        saved = true;
    }

    void ComboBox::edited(hstring const& text, bool backspace)
    {
        remember_selection();
        editing = true;
        previewIndex = IsTextSearchEnabled() ? search(text, 0, backspace) : -1;
        auto match = previewIndex >= 0 ? display_text(Items().GetAt(previewIndex)) : text;
        if (previewIndex >= 0 && SelectionChangedTrigger() == Trigger::Always)
        {
            select_only(previewIndex);
            editing = true;
        }
        set_text(match, text.size());
        if (IsDropDownOpen())
        {
            if (previewIndex >= 0) scroll_to(previewIndex);
            refresh_containers();
        }
        update_content();
    }

    void ComboBox::submit(bool cancel)
    {
        if (submitted) return;
        submitted = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ submitted };
        if (cancel && saved)
        {
            if (originalIndex >= 0) select_only(originalIndex);
            else if (IsEditable() && originalItem.get()) SelectedItem(originalItem.get());
            else select_only(-1);
            if (IsEditable()) set_text(originalText, 0);
        }
        else if (IsEditable() && editing)
        {
            auto text = Text();
            if (previewIndex >= 0 && uint32_t(previewIndex) < Items().Size()) select_only(previewIndex);
            else if (std::wstring_view(text).find_first_not_of(L' ') != std::wstring_view::npos &&
                !(SelectedIndex() < 0 && SelectedItem() && display_text(SelectedItem()) == text))
            {
                auto args = make<ComboBoxTextSubmittedEventArgs>(text);
                using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::ComboBox,
                    Controls::ComboBoxTextSubmittedEventArgs>;
                raise<Handler>(L"Microsoft.UI.Xaml.Controls.ComboBox.TextSubmitted", self().as<Controls::ComboBox>(), args);
                if (!args.Handled())
                {
                    // The handler may have appended an exact match to Items.
                    int32_t index = search(text, 0, true);
                    if (index >= 0) select_only(index);
                    else SelectedItem(box_value(text));
                }
            }
            set_text(display_text(SelectedItem()), 0);
        }
        editing = saved = false;
        originalIndex = previewIndex = -1;
        originalItem.set(nullptr);
        originalText.clear();
        searchText.clear();
    }

    void ComboBox::finish(bool cancel)
    {
        if (IsDropDownOpen())
        {
            cancelPending = cancel;
            IsDropDownOpen(false);
        }
        else
        {
            submit(cancel);
            update_content();
        }
    }

    void ComboBox::activate(int32_t index, bool)
    {
        if (!selectable(index)) return;
        editing = false;
        select_only(index);
        finish(false);
        if (IsEditable() && editor.get()) editor.get().Focus(Xaml::FocusState::Programmatic);
        else Focus(Xaml::FocusState::Programmatic);
    }

    bool ComboBox::highlighted(int32_t index, bool isSelected)
    {
        if (IsDropDownOpen() && SelectionChangedTrigger() == Trigger::Committed)
            return index >= 0 && index == previewIndex;
        return isSelected;
    }

    void ComboBox::preview(int32_t index)
    {
        if (!selectable(index)) return;
        previewIndex = index;
        if (SelectionChangedTrigger() == Trigger::Always) select_only(index);
        if (IsEditable())
        {
            editing = true;
            set_text(display_text(Items().GetAt(index)), 0);
            scroll_to(index);
        }
        else focus_item(index, Xaml::FocusState::Keyboard);
        refresh_containers();
    }

    void ComboBox::OnCharacterReceived(CharacterArgs const& args)
    {
        if (!IsEnabled() || args.Handled() || args.Character() < 0x20) return;
        auto character = wchar_t(args.Character());
        if (IsEditable())
        {
            if (editor.get()) return;
            auto value = std::wstring(Text());
            value.replace(caret, selectedLength, 1, character);
            auto position = caret + 1;
            edited(hstring(value), false);
            if (position < value.size()) { caret = position; selectedLength = 0; }
        }
        else
        {
            if (!IsTextSearchEnabled()) return;
            auto now = GetTickCount64();
            bool first = searchText.empty() || now - searchTime > 1000;
            if (first) searchText.clear();
            searchTime = now;
            auto current = SelectedIndex();
            if (searchText.size() <= 256) searchText = searchText + hstring(std::wstring_view(&character, 1));
            auto found = search(searchText, first ? current + 1 : std::max(0, current), false);
            if (found >= 0)
            {
                select_only(found);
                if (IsDropDownOpen()) focus_item(found, Xaml::FocusState::Keyboard);
            }
        }
        args.Handled(true);
    }

    void ComboBox::OnKeyDown(KeyArgs const& args)
    {
        if (!IsEnabled() || args.Handled()) return;
        auto key = args.Key();
        auto open = IsDropDownOpen();
        bool alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
        bool control = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        if (key == Key::Escape || key == Key::GamepadB)
        {
            if (!open && !IsEditable()) return;
            finish(true);
        }
        else if (key == Key::Tab)
        {
            if (open || IsEditable()) finish(false);
            return;
        }
        else if ((key == Key::F4 && !alt && !control) || (alt && (key == Key::Up || key == Key::Down)))
            IsDropDownOpen(!open);
        else if (key == Key::Enter || key == Key::Space || key == Key::GamepadA)
        {
            if (key == Key::Space && (IsEditable() ||
                (IsTextSearchEnabled() && !searchText.empty() && GetTickCount64() - searchTime <= 1000))) return;
            if (open)
            {
                if (!IsEditable() && previewIndex >= 0)
                {
                    if (control && selected(previewIndex)) select_only(-1);
                    else activate(previewIndex, false);
                }
                else finish(false);
            }
            else if (IsEditable() && key == Key::Enter) finish(false);
            else IsDropDownOpen(true);
        }
        else if (IsEditable() && !editor.get() && (key == Key::Back || key == Key::Delete))
        {
            auto value = std::wstring(Text());
            if (!selectedLength && key == Key::Back && caret) { --caret; selectedLength = 1; }
            if (!selectedLength && key == Key::Delete && caret < value.size()) selectedLength = 1;
            if (selectedLength)
            {
                auto position = caret;
                value.erase(position, selectedLength);
                edited(hstring(value), true);
                caret = position;
                selectedLength = 0;
            }
        }
        else if (IsEditable() && !editor.get() && control && key == Key::A)
        {
            caret = 0;
            selectedLength = Text().size();
        }
        else if (IsEditable() && (key == Key::Home || key == Key::End || key == Key::Left || key == Key::Right))
        {
            if (editor.get()) return;
            auto size = Text().size();
            if (key == Key::Home) caret = 0;
            else if (key == Key::End) caret = size;
            else if (key == Key::Left && caret && !selectedLength) --caret;
            else if (key == Key::Right) caret = std::min(size, caret + std::max(1u, selectedLength));
            selectedLength = 0;
        }
        else if (!open && IsEditable() && (key == Key::Up || key == Key::Down)) IsDropDownOpen(true);
        else
        {
            if (key == Key::Left || key == Key::Right) return;
            auto index = navigate(key, open ? previewIndex : SelectedIndex());
            if (index < 0) return;
            if (open) preview(index);
            else select_only(index);
        }
        args.Handled(true);
    }

    void ComboBox::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        Selector::OnGotFocus(args);
        if (IsEditable() && args.OriginalSource() == self())
            if (auto text = editor.get()) text.Focus(Xaml::FocusState::Programmatic);
    }

    void ComboBox::OnLostFocus(Xaml::RoutedEventArgs const& args)
    {
        if (IsDropDownOpen() && showing) return;
        Selector::OnLostFocus(args);
        if (!active && editing) finish(false);
    }

    void ComboBox::OnPointerEntered(PointerArgs const&)
    {
        pointerOver = true;
        update_state(true);
    }

    void ComboBox::OnPointerExited(PointerArgs const&)
    {
        pointerOver = pressed = false;
        update_state(true);
    }

    void ComboBox::OnPointerPressed(PointerArgs const& args)
    {
        if (!IsEnabled() || !args.GetCurrentPoint(self()).Properties().IsLeftButtonPressed()) return;
        if (IsEditable() && editor.get())
            for (auto source = args.OriginalSource().try_as<Visual>(); source; source = node(source).visual_parent())
                if (source == editor.get()) return;
        Focus(Xaml::FocusState::Pointer);
        pressed = true;
        update_state(true);
        args.Handled(true);
    }

    void ComboBox::OnPointerReleased(PointerArgs const& args)
    {
        if (!std::exchange(pressed, false)) return;
        args.Handled(true);
        if (IsEnabled()) IsDropDownOpen(!IsDropDownOpen());
        update_state(true);
    }

    void ComboBox::OnPointerCaptureLost(PointerArgs const&)
    {
        pressed = false;
        update_state(true);
    }

    void ComboBox::OnPointerWheelChanged(PointerArgs const& args)
    {
        if (!IsEnabled() || !active) return;
        auto delta = args.GetCurrentPoint(self()).Properties().MouseWheelDelta();
        if (!IsDropDownOpen() && delta)
        {
            auto index = navigate(delta < 0 ? Key::Down : Key::Up, SelectedIndex());
            if (index >= 0) select_only(index);
        }
        args.Handled(true);
    }
#elif defined(WINUI_XAML_FROM_COMBOBOXTEMPLATE)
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
#else
#include "xaml/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ComboBox/ComboBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ComboBox/ComboBoxItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml.Automation/AutomationProperty/AutomationProperty.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "Controls.Primitives.ComboBoxHelper.mux.g.h"
#include "Controls.Primitives.ComboBoxTemplateSettings.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using SettingsImpl = Primitives::implementation::ComboBoxTemplateSettings;
    using Helper = Primitives::implementation::ComboBoxHelper;
    using VisibilityState = Xaml::Visibility;

    ComboBox::Settings ComboBox::TemplateSettings()
    {
        if (!settings.get()) settings.set(make_self<SettingsImpl>().as<Settings>());
        return settings.get();
    }

    ComboBox::Peer ComboBox::OnCreateAutomationPeer()
    {
        return Automation::Peers::ComboBoxAutomationPeer(self().as<Controls::ComboBox>());
    }

    void ComboBox::OnDropDownOpened(Object const& e)
    {
        raise<winrt::Windows::Foundation::EventHandler<Object>>(
            L"Microsoft.UI.Xaml.Controls.ComboBox.DropDownOpened", self(), e);
    }

    void ComboBox::OnDropDownClosed(Object const& e)
    {
        raise<winrt::Windows::Foundation::EventHandler<Object>>(
            L"Microsoft.UI.Xaml.Controls.ComboBox.DropDownClosed", self(), e);
    }

    void ComboBox::notify_drop_down(bool open)
    {
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        Xaml::implementation::ElementSoundPlayer::request(open ? Xaml::ElementSoundKind::Show : Xaml::ElementSoundKind::Hide, self());
        if (open) overridable().OnDropDownOpened(args.as<Object>());
        else overridable().OnDropDownClosed(args.as<Object>());

        using namespace Automation::Peers;
        if (AutomationPeer::ListenerExists(AutomationEvents::PropertyChanged))
            if (auto current = FrameworkElementAutomationPeer::CreatePeerForElement(self()))
            {
                using State = Automation::ExpandCollapseState;
                current.RaisePropertyChangedEvent(make<Automation::implementation::AutomationProperty>(30070),
                    box_value(int32_t(open ? State::Collapsed : State::Expanded)),
                    box_value(int32_t(open ? State::Expanded : State::Collapsed)));
            }
    }

    void ComboBox::drop_down(bool open)
    {
        if (open)
        {
            remember_selection();
            if (!applied) ApplyTemplate();
            if (!editing) previewIndex = SelectedIndex();
            if (previewIndex < 0 && !IsEditable()) previewIndex = navigate(mux::runtime::Key::Home, -1);
            update_content();
            show_popup();
            notify_drop_down(true);
            if (!IsDropDownOpen()) return;
            if (host()) UpdateLayout();
            layout_popup();
            update_state(true);
            if (IsEditable())
            {
                if (auto part = editor.get()) part.Focus(Xaml::FocusState::Programmatic);
                else Focus(Xaml::FocusState::Programmatic);
            }
            else if (previewIndex >= 0)
            {
                if (SelectionChangedTrigger() == ComboBoxSelectionChangedTrigger::Always)
                    select_only(previewIndex);
                focus_item(previewIndex, Xaml::FocusState::Programmatic);
            }
            refresh_containers();
        }
        else
        {
            submit(std::exchange(cancelPending, false));
            if (IsDropDownOpen()) return;
            previewIndex = -1;
            focusedIndex = -1;
            layout_popup();
            hide_popup();
            update_content();
            update_corners();
            notify_drop_down(false);
            update_state(true);
        }
    }

    void ComboBox::show_popup()
    {
        if (!host() || showing) return;
        showing = true;
        auto viewer = scroller.get();
        if (!viewer)
        {
            viewer = Controls::ScrollViewer{};
            viewer.Name(L"ScrollViewer");
            scroller.set(viewer);
        }
        viewer.IsTabStop(false);
        viewer.HorizontalScrollMode(Controls::ScrollMode::Disabled);
        viewer.VerticalScrollBarVisibility(Controls::ScrollBarVisibility::Auto);
        if (!panel.get()) viewer.Content(ItemsControl::default_content());
        else if (viewer.Content() != panel.get()) viewer.Content(panel.get());
        viewer.ChangeView(0., 0., nullptr, true);

        auto closed = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get(); owner && owner->IsDropDownOpen() && owner->showing)
            {
                if (auto part = owner->popup.get(); part && part.IsOpen()) return;
                if (auto drop = owner->flyout.get(); drop && drop.IsOpen()) return;
                owner->finish((GetKeyState(VK_ESCAPE) & 0x8000) != 0);
            }
        };
        if (auto part = popup.get())
        {
            part.IsLightDismissEnabled(true);
            part.LightDismissOverlayMode(LightDismissOverlayMode());
            if (!part.Child()) part.Child(viewer);
            popupClosed = part.Closed(closed);
            layout_popup();
            part.IsOpen(true);
        }
        else
        {
            Controls::Flyout drop;
            Controls::Border frame;
            frame.Name(L"PopupBorder");
            frame.CornerRadius(CornerRadius());
            auto background = Background();
            if (auto themed = resource(L"ComboBoxDropDownBackground"))
                background = (*themed).try_as<Media::Brush>();
            if (!background)
            {
                using Color = winrt::Windows::UI::Color;
                background = Media::SolidColorBrush(ActualTheme() == Xaml::ElementTheme::Dark ?
                    Color{ 255, 32, 32, 32 } : Color{ 255, 255, 255, 255 });
            }
            frame.Background(background);
            frame.BorderBrush(BorderBrush());
            frame.BorderThickness(BorderThickness());
            frame.Child(viewer);
            popupBorder = frame;
            drop.Content(frame);
            drop.Placement(Primitives::FlyoutPlacementMode::BottomEdgeAlignedLeft);
            drop.LightDismissOverlayMode(LightDismissOverlayMode());
            drop.Closed(closed);
            flyout.set(drop);
            layout_popup();
            drop.ShowAt(element());
        }
        update_corners();
    }

    void ComboBox::hide_popup()
    {
        if (!std::exchange(showing, false)) return;
        if (auto part = popup.get())
        {
            if (popupClosed) part.Closed(std::exchange(popupClosed, event_token{}));
            if (part.IsOpen()) part.IsOpen(false);
        }
        if (auto drop = flyout.get())
        {
            drop.Hide();
            if (auto frame = popupBorder.get()) frame.Child(nullptr);
            drop.Content(nullptr);
            flyout.set(nullptr);
            popupBorder = {};
        }
    }

    void ComboBox::loaded(bool live, bool deferred)
    {
        if (!live && IsDropDownOpen()) IsDropDownOpen(false);
        Selector::loaded(live, deferred);
        if (live && IsDropDownOpen()) show_popup();
    }

    void ComboBox::layout_popup()
    {
        auto viewer = scroller.get();
        if (!viewer) return;
        auto bounds = absolute();
        auto root = XamlRoot();
        auto area = root ? root.Size() : Size{ INFINITY, INFINITY };
        double below = std::max(0.f, area.Height - bounds.Y - bounds.Height);
        double above = std::max(0.f, bounds.Y);
        double maximum = std::min(std::max(0., MaxDropDownHeight()), std::max(above, below));
        double minimum = 80.;
        if (auto value = resource(L"ComboBoxPopupThemeMinWidth"))
            minimum = (*value).try_as<double>().value_or(minimum);
        minimum = std::min<double>(area.Width, minimum);
        viewer.MinWidth(std::max<double>(bounds.Width, minimum));
        viewer.MaxHeight(maximum);
        auto extent = std::min<double>(maximum, viewer.ExtentHeight());
        openedUp = extent > below && above > below;
        double offset = openedUp ? -extent : bounds.Height;
        if (auto part = popup.get()) part.VerticalOffset(offset);
        auto target = get_self<SettingsImpl>(TemplateSettings());
        target->update(SettingsImpl::DropDownClosedHeightDescriptor, Source::Inherited, box_value(double(bounds.Height)));
        target->update(SettingsImpl::DropDownOpenedHeightDescriptor, Source::Inherited, box_value(extent));
        target->update(SettingsImpl::DropDownOffsetDescriptor, Source::Inherited, box_value(offset + (extent - bounds.Height) / 2));
        target->update(SettingsImpl::DropDownContentMinWidthDescriptor, Source::Inherited, box_value(minimum));
        if (auto selectedRow = ContainerFromIndex(SelectedIndex()).try_as<Visual>())
            target->update(SettingsImpl::SelectedItemDirectionDescriptor, Source::Inherited,
                box_value(node(selectedRow).absolute().Y > bounds.Y ? Primitives::AnimationDirection::Top :
                    Primitives::AnimationDirection::Bottom));
        update_corners();
    }

    void ComboBox::update_corners()
    {
        if (!IsEditable() || !Helper::GetKeepInteriorCornersSquare(self().as<Controls::ComboBox>())) return;
        auto textRadius = CornerRadius();
        auto popupRadius = textRadius;
        if (auto radius = resource(L"OverlayCornerRadius"))
            popupRadius = (*radius).try_as<Xaml::CornerRadius>().value_or(textRadius);
        if (IsDropDownOpen())
        {
            auto& top = openedUp ? popupRadius : textRadius;
            auto& bottom = openedUp ? textRadius : popupRadius;
            top.BottomLeft = top.BottomRight = 0;
            bottom.TopLeft = bottom.TopRight = 0;
        }
        if (auto frame = popupBorder.get()) frame.CornerRadius(popupRadius);
        if (auto text = editor.get()) text.CornerRadius(textRadius);
    }

    ComboBox::Size ComboBox::ArrangeOverride(Size const& size)
    {
        auto result = Selector::ArrangeOverride(size);
        if (showing) layout_popup();
        return result;
    }

    void ComboBox::selection_changed(int32_t previous, int32_t current)
    {
        previewIndex = current;
        if (IsEditable())
        {
            editing = false;
            set_text(display_text(SelectedItem()), 0);
        }
        if (IsDropDownOpen())
        {
            if (!IsEditable()) Selector::selection_changed(previous, current);
            refresh_containers();
        }
        else update_content();
        update_state(false);
        if (!IsEditable() && current != previous) validate_input();
    }

    void ComboBox::items_changed(Change const& change)
    {
        restore_content();
        Selector::items_changed(change);
        if (saved && originalIndex >= 0)
        {
            originalIndex = index_of(originalItem.get());
            if (originalIndex < 0)
            {
                originalItem.set(nullptr);
                originalText.clear();
            }
        }
        if (IsDropDownOpen())
        {
            previewIndex = editing ? search(Text(), 0, true) : SelectedIndex();
            if (previewIndex < 0 && !IsEditable()) previewIndex = navigate(mux::runtime::Key::Home, -1);
            refresh_containers();
        }
        update_content();
    }

    void ComboBox::replaced(Property const& key, Object const& old, Object const& value)
    {
        if (&key == &ItemsPanelDescriptor)
        {
            // ItemsControl normally replaces its entire template child here. The ComboBox
            // owns a separate drop-down tree and must keep the text editor and focus intact.
            Control::replaced(key, old, value);
            if (auto viewer = scroller.get(); viewer && panel.get())
            {
                restore_content();
                clear_slots();
                viewer.Content(nullptr);
                panel.set(nullptr);
                if (showing)
                {
                    viewer.Content(ItemsControl::default_content());
                    layout_popup();
                }
                update_content();
            }
            return;
        }
        if (&key == &TemplateDescriptor)
        {
            if (IsDropDownOpen()) IsDropDownOpen(false);
            restore_content();
            if (auto viewer = scroller.get())
            {
                viewer.KeyDown(std::exchange(viewerKey, event_token{}));
                viewer.CharacterReceived(std::exchange(viewerCharacter, event_token{}));
                viewer.Content(nullptr);
            }
            clear_slots();
            panel.set(nullptr);
            scroller.set(nullptr);
            popup = {};
            content = {};
            if (auto text = editor.get())
            {
                text.TextChanged(std::exchange(editorChanged, event_token{}));
                text.PreviewKeyDown(std::exchange(editorKey, event_token{}));
            }
            editor = {};
            dismissLayer = {};
            popupBorder = {};
            headerLayout = {};
        }
        ValidationBase::replaced(key, old, value);
        if (&key == &TextDescriptor && IsEditable()) validate_input();
        if (&key == &IsDropDownOpenDescriptor) drop_down(IsDropDownOpen());
        else if (&key == &IsEnabledDescriptor || &key == &VisibilityDescriptor)
        {
            if (!IsEnabled() || Visibility() != VisibilityState::Visible) IsDropDownOpen(false);
            update_state(true);
        }
        else if (&key == &TextDescriptor && !writingText && IsEditable())
        {
            set_text(Text(), Text().size());
            editing = true;
            previewIndex = -1;
            update_content();
        }
        else if (&key == &MaxDropDownHeightDescriptor) layout_popup();
        else if (&key == &LightDismissOverlayModeDescriptor)
        {
            if (auto part = popup.get()) part.LightDismissOverlayMode(LightDismissOverlayMode());
            if (auto drop = flyout.get()) drop.LightDismissOverlayMode(LightDismissOverlayMode());
        }
        else if (&key == &CornerRadiusDescriptor || &key == &Helper::KeepInteriorCornersSquareDescriptor)
            update_corners();
        else if (&key == &IsEditableDescriptor || &key == &TextBoxStyleDescriptor ||
            &key == &HeaderDescriptor || &key == &HeaderTemplateDescriptor || &key == &DescriptionDescriptor ||
            &key == &PlaceholderForegroundDescriptor || &key == &PlaceholderTextDescriptor ||
            &key == &DisplayMemberPathDescriptor || &key == &ItemTemplateDescriptor || &key == &ItemTemplateSelectorDescriptor
#ifdef MUX_PRERELEASE
            || &key == &HeaderPlacementDescriptor
#endif
            )
        {
            if (&key == &IsEditableDescriptor)
            {
                if (!IsEditable() && SelectedIndex() < 0 && SelectedItem()) select_only(-1);
                if (IsEditable() && SelectedItem()) set_text(display_text(SelectedItem()), 0);
            }
            update_parts();
            update_content();
            update_state(false);
        }
    }

    double ComboBox::DefaultMaxDropDownHeight() { return INFINITY; }

    bool ComboBox::DefaultIsTextSearchEnabled() { return true; }

    bool ComboBox::IsSelectionBoxHighlighted() { return highlightedBox; }

    ComboBox::Object ComboBox::SelectionBoxItem() { return selectionContent.get(); }

    Xaml::DataTemplate ComboBox::SelectionBoxItemTemplate() { return selectionTemplate.get(); }

    bool ComboBox::IsItemItsOwnContainerOverride(Object const& item) { return !!item.try_as<Controls::ComboBoxItem>(); }

    ComboBox::Container ComboBox::GetContainerForItemOverride() { return Controls::ComboBoxItem{}; }

    bool ComboBox::allow_custom() { return IsEditable(); }

    void ComboBox::OnPointerCanceled(PointerArgs const& e) { OnPointerCaptureLost(e); }

    Controls::ContentPresenter ComboBox::presenter() { return content.get(); }

    Controls::TextBox ComboBox::editable_text() { return editor.get(); }

    ComboBox::Visual ComboBox::light_dismiss() { return dismissLayer.get(); }
}
#endif

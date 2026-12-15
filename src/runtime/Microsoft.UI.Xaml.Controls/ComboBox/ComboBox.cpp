// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ComboBox/ComboBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ComboBox/ComboBoxItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml.Automation/AutomationProperty/AutomationProperty.mux.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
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
}

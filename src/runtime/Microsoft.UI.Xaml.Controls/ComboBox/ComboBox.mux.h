// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ComboBox.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InputValidationCommand/InputValidationControl.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ComboBox : validation::InputControl<Controls::ComboBox,
        generated::ComboBoxT<ComboBox, Controls::IInputValidationControl, Controls::IInputValidationControl2>, 566, 2340>
    {
        using PointerArgs = Input::PointerRoutedEventArgs;
        using KeyArgs = Input::KeyRoutedEventArgs;
        using CharacterArgs = Input::CharacterReceivedRoutedEventArgs;
        using Popup = Primitives::Popup;
        using Settings = Primitives::ComboBoxTemplateSettings;

        static double DefaultMaxDropDownHeight() { return INFINITY; }
        static bool DefaultIsTextSearchEnabled() { return true; }
        bool IsSelectionBoxHighlighted() { return highlightedBox; }
        Object SelectionBoxItem() { return selectionContent.get(); }
        Xaml::DataTemplate SelectionBoxItemTemplate() { return selectionTemplate.get(); }
        Settings TemplateSettings();
        virtual void OnDropDownOpened(Object const&);
        virtual void OnDropDownClosed(Object const&);

        Peer OnCreateAutomationPeer() override;
        bool IsItemItsOwnContainerOverride(Object const& item) override { return !!item.try_as<Controls::ComboBoxItem>(); }
        Container GetContainerForItemOverride() override { return Controls::ComboBoxItem{}; }
        bool allow_custom() override { return IsEditable(); }
        bool highlighted(int32_t index, bool isSelected) override;
        void activate(int32_t index, bool pointer) override;
        void selection_changed(int32_t, int32_t) override;
        void items_changed(Change const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void loaded(bool, bool) override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        Size ArrangeOverride(Size const&) override;
        void update_state(bool) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void OnCharacterReceived(CharacterArgs const&) override;
        void OnKeyDown(KeyArgs const&) override;
        void OnPointerEntered(PointerArgs const&) override;
        void OnPointerExited(PointerArgs const&) override;
        void OnPointerPressed(PointerArgs const&) override;
        void OnPointerReleased(PointerArgs const&) override;
        void OnPointerCaptureLost(PointerArgs const&) override;
        void OnPointerCanceled(PointerArgs const& e) override { OnPointerCaptureLost(e); }
        void OnPointerWheelChanged(PointerArgs const&) override;
        Controls::ContentPresenter presenter() { return content.get(); }
        Controls::TextBox editable_text() { return editor.get(); }
        Visual light_dismiss() { return dismissLayer.get(); }
    private:
        void drop_down(bool);
        void notify_drop_down(bool);
        void show_popup();
        void hide_popup();
        void layout_popup();
        void update_corners();
        void update_parts();
        void update_content();
        void restore_content();
        void preview(int32_t);
        hstring display_text(Object const&);
        int32_t search(hstring const&, int32_t, bool);
        void set_text(hstring const&, uint32_t);
        void edited(hstring const&, bool);
        void remember_selection();
        void submit(bool cancel);
        void finish(bool cancel);

        mux::runtime::tracker_ref<Settings> settings{ tracking };
        mux::runtime::tracker_ref<Object> selectionContent{ tracking }, originalItem{ tracking };
        mux::runtime::tracker_ref<Xaml::DataTemplate> selectionTemplate{ tracking };
        mux::runtime::tracker_ref<Controls::Flyout> flyout{ tracking };
        mux::runtime::tracker_ref<Controls::ScrollViewer> scroller{ tracking };
        weak_ref<Popup> popup;
        weak_ref<Controls::ContentPresenter> content;
        weak_ref<Controls::ComboBoxItem> swapped;
        weak_ref<Controls::TextBox> editor;
        weak_ref<Controls::Border> popupBorder;
        weak_ref<Visual> dismissLayer;
        weak_ref<Controls::StackPanel> headerLayout;
        event_token popupClosed{}, editorChanged{}, editorKey{}, viewerKey{}, viewerCharacter{};
        hstring searchText, originalText;
        uint64_t searchTime{};
        uint32_t caret{}, selectedLength{};
        int32_t previewIndex{ -1 }, originalIndex{ -1 };
        bool pointerOver{}, pressed{}, highlightedBox{}, openedUp{};
        bool editing{}, writingText{}, submitted{}, cancelPending{}, saved{}, showing{}, updatingContent{};
    };
}

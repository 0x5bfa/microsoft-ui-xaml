// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_LISTVIEWDRAG)
    void ListViewItem::OnPointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        SelectorItem::OnPointerPressed(e);
        if (auto view = selector.get().try_as<Controls::ListViewBase>(); view && pressed)
            get_self<ListViewBase>(view)->watch_press(view.IndexFromContainer(self()), e);
    }
#elif defined(WINUI_XAML_FROM_LISTVIEWSELECTION)
    void ListViewItem::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (auto view = selector.get().try_as<Controls::ListViewBase>())
            get_self<ListViewBase>(view)->OnKeyDown(args);
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/ListView/ListViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/GridView/GridViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ListViewItemPresenter/ListViewItemPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/GridViewItemPresenter/GridViewItemPresenter.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Mode = Controls::ListViewSelectionMode;

    template<class Row>
    static void item_states(Row& row, bool transitions)
    {
        row.InvalidateMeasure();
        if (!row.Template()) return;
        auto control = row.self().template as<Controls::Control>();
        auto view = Controls::ItemsControl::GetItemsOwner(control).template try_as<Controls::ListViewBase>();
        auto mode = view ? view.SelectionMode() : Mode::Single;
        bool selected = row.IsSelected() && mode != Mode::None;
        auto state = [&](wchar_t const* name) { Xaml::VisualStateManager::GoToState(control, name, transitions); };
        auto focus = row.FocusState();
        state(!row.IsEnabled() || focus == Xaml::FocusState::Unfocused ? L"Unfocused" :
            focus == Xaml::FocusState::Pointer ? L"PointerFocused" : L"Focused");
        state(view && mode == Mode::Multiple && view.IsMultiSelectCheckBoxEnabled() ? L"MultiSelectEnabled" : L"MultiSelectDisabled");
        state(mode == Mode::Single || mode == Mode::Extended ? L"SelectionIndicatorEnabled" : L"SelectionIndicatorDisabled");
        if (row.IsEnabled())
        {
            state(L"Enabled");
            if (selected) state(row.is_pressed() ? L"PressedSelected" : row.pointer_over() ? L"PointerOverSelected" : L"Selected");
            else state(row.is_pressed() ? L"Pressed" : row.pointer_over() ? L"PointerOver" : L"Normal");
        }
        else
        {
            state(selected ? L"Selected" : L"Normal");
            state(L"Disabled");
            if (selected) state(L"SelectedDisabled");
        }
        state(L"NoReorderHint");
        if (!view || !view.IsDragSource()) state(L"NotDragging");
        else
        {
            auto count = row.TemplateSettings().DragItemsCount();
            if (view.CanReorderItems())
                state(count > 1 ? L"MultipleReorderingPrimary" : count ? L"Reordering" : L"ReorderingTarget");
            else state(count > 1 ? L"MultipleDraggingPrimary" : count ? L"Dragging" :
                selected ? L"MultipleDraggingSecondary" : L"DraggingTarget");
        }
    }

    template<class Row>
    static void paint_item(Row& row, mux::runtime::Surface& surface, mux::runtime::Rect const& bounds, double opacity)
    {
        if (row.Template()) return;
        auto view = Controls::ItemsControl::GetItemsOwner(row.self()).template try_as<Controls::ListViewBase>();
        auto mode = view ? view.SelectionMode() : Mode::Single;
        bool selected = row.IsSelected() && mode != Mode::None;
        bool multi = view && mode == Mode::Multiple && view.IsMultiSelectCheckBoxEnabled();
        bool grid = !!row.self().template try_as<Controls::GridViewItem>();
        if (!row.IsEnabled()) opacity *= .3;
        if (selected || row.pointer_over() || row.is_pressed())
        {
            hstring key{ grid ? L"GridViewItemBackground" : L"ListViewItemBackground" };
            if (selected) key = key + L"Selected";
            if (row.is_pressed()) key = key + L"Pressed";
            else if (row.pointer_over()) key = key + L"PointerOver";
            Media::Brush background{ nullptr };
            if (auto brush = row.resource(key)) background = (*brush).template try_as<Media::Brush>();
            if (!background)
                background = Media::SolidColorBrush({ uint8_t(row.is_pressed() ? 64 : 36), 128, 128, 128 });
            surface.box(bounds, background, nullptr, {}, opacity, row.CornerRadius(), row.BackgroundSizing());
        }
        if (!multi && !selected) return;
        Media::Brush accent{ nullptr };
        if (auto value = row.resource(L"AccentFillColorDefaultBrush")) accent = (*value).template try_as<Media::Brush>();
        if (!accent) accent = Media::SolidColorBrush({ 255, 0, 103, 192 });
        if (multi)
        {
            auto x = bounds.X + 8, y = bounds.Y + (bounds.Height - 18) / 2;
            surface.box({ x, y, 18, 18 }, selected ? accent : nullptr, accent, { 1, 1, 1, 1 },
                opacity, { 3, 3, 3, 3 }, row.BackgroundSizing());
            if (selected)
            {
                auto white = Media::SolidColorBrush({ 255, 255, 255, 255 });
                for (int i = 0; i < 10; ++i)
                    surface.fill({ x + 3 + float(i), y + 11 - float(std::abs(i - 3)), 2, 2 }, white, opacity);
            }
        }
        else if (grid) surface.box(bounds, nullptr, accent, { 2, 2, 2, 2 }, opacity, row.CornerRadius(), row.BackgroundSizing());
        else surface.box({ bounds.X, bounds.Y + bounds.Height * .2f, 3, bounds.Height * .6f }, accent,
            nullptr, {}, opacity, { 1.5, 1.5, 1.5, 1.5 }, row.BackgroundSizing());
    }

    ListViewItem::Visual ListViewItem::default_content()
    {
        auto owner = selector.get().try_as<Controls::ListViewBase>();
        auto pad = resource(L"ListViewItemPadding");
        auto value = pad ? unbox_value_or<Xaml::Thickness>(*pad, {}) : Xaml::Thickness{ 12, 8, 12, 8 };
        if (owner && owner.SelectionMode() == Mode::Multiple && owner.IsMultiSelectCheckBoxEnabled()) value.Left += 24;
        update(PaddingDescriptor, Source::Inherited, box_value(value));
        return SelectorItem::default_content();
    }

    void ListViewItem::update_state(bool transitions) { item_states(*this, transitions); }

    void ListViewItem::paint(Surface& surface, Rect const& bounds, double opacity)
    {
        SelectorItem::paint(surface, bounds, opacity);
        paint_item(*this, surface, bounds, opacity);
    }

#define WINUI_XAML_LISTVIEWITEM
#include "xaml/Microsoft.UI.Xaml.Controls/GridView/GridViewItem.cpp"
#undef WINUI_XAML_LISTVIEWITEM

    ListViewItem::Settings ListViewItem::TemplateSettings()
    {
        if (!settings.get()) settings.set(make_self<SettingsImpl>().as<Settings>());
        return settings.get();
    }

    void ListViewItem::drag_count(int32_t count)
    {
        get_self<SettingsImpl>(TemplateSettings())->update(SettingsImpl::DragItemsCountDescriptor,
            Source::Inherited, box_value(count));
        update_state(true);
    }

    ListViewItem::Peer ListViewItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::ListViewItemAutomationPeer(self().as<Controls::ListViewItem>());
    }

    bool ListViewItem::pointer_over() const { return pointerOver; }

    bool ListViewItem::is_pressed() const { return pressed; }
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    template<class Presenter, class Item>
    static void draw_item(Presenter& presenter, Item& row, mux::runtime::Surface& surface,
        mux::runtime::Rect const& bounds, double opacity)
    {
        auto view = Controls::ItemsControl::GetItemsOwner(row.self()).template try_as<Controls::ListViewBase>();
        bool selected = row.IsSelected() && (!view || view.SelectionMode() != Controls::ListViewSelectionMode::None);
        bool over = row.IsEnabled() && row.pointer_over();
        bool down = row.IsEnabled() && row.is_pressed();
        if (!row.IsEnabled()) opacity *= presenter.DisabledOpacity();
        Media::Brush brush = selected ? presenter.SelectedBackground() : nullptr;
        Media::Brush border{ nullptr };
        if (over) brush = selected ? presenter.SelectedPointerOverBackground() : presenter.PointerOverBackground();
        if (over && selected) border = presenter.SelectedPointerOverBorderBrush();
        if constexpr (requires { presenter.SelectedPressedBackground(); })
        {
            if (down) brush = selected ? presenter.SelectedPressedBackground() : presenter.PressedBackground();
            if (!row.IsEnabled() && selected && presenter.SelectedDisabledBackground()) brush = presenter.SelectedDisabledBackground();
            if (selected && !border) border = down ? presenter.SelectedPressedBorderBrush() : presenter.SelectedBorderBrush();
            if (!selected && over) border = presenter.PointerOverBorderBrush();
        }
        if (row.TemplateSettings().DragItemsCount())
        {
            opacity *= presenter.DragOpacity();
            brush = presenter.DragBackground();
        }
        if (row.FocusState() == Xaml::FocusState::Keyboard && presenter.FocusBorderBrush()) border = presenter.FocusBorderBrush();
        surface.box(bounds, brush, border, presenter.SelectedBorderThickness(), opacity,
            presenter.CornerRadius(), presenter.BackgroundSizing());
        if constexpr (requires { presenter.SelectionIndicatorVisualEnabled(); })
        {
            if (selected && presenter.SelectionIndicatorVisualEnabled() &&
                (!view || view.SelectionMode() != Controls::ListViewSelectionMode::Multiple))
            {
                auto indicator = !row.IsEnabled() ? presenter.SelectionIndicatorDisabledBrush() :
                    down ? presenter.SelectionIndicatorPressedBrush() : over ? presenter.SelectionIndicatorPointerOverBrush() : nullptr;
                if (!indicator) indicator = presenter.SelectionIndicatorBrush();
                surface.box({ bounds.X, bounds.Y + bounds.Height * .2f, 3, bounds.Height * .6f }, indicator, nullptr, {},
                    opacity, presenter.SelectionIndicatorCornerRadius(), presenter.BackgroundSizing());
            }
        }
        if (view && view.SelectionMode() == Controls::ListViewSelectionMode::Multiple &&
            view.IsMultiSelectCheckBoxEnabled() && presenter.SelectionCheckMarkVisualEnabled())
        {
            auto x = bounds.X + 8, y = bounds.Y + (bounds.Height - 18) / 2;
            Media::Brush fill{ nullptr }, edge = presenter.CheckBrush();
            Xaml::CornerRadius radius{};
            if constexpr (requires { presenter.CheckBoxBrush(); })
            {
                fill = selected ? presenter.CheckBoxSelectedBrush() : presenter.CheckBoxBrush();
                edge = presenter.CheckBoxBorderBrush();
                radius = presenter.CheckBoxCornerRadius();
            }
            surface.box({ x, y, 18, 18 }, fill, edge, { 1, 1, 1, 1 }, opacity, radius, presenter.BackgroundSizing());
            if (selected)
                for (int i = 0; i < 10; ++i)
                    surface.fill({ x + 3 + float(i), y + 11 - float(std::abs(i - 3)), 2, 2 }, presenter.CheckBrush(), opacity);
        }
    }

#define WINUI_XAML_LISTVIEWITEM
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ListViewItemPresenter/ListViewItemPresenter.cpp"
#undef WINUI_XAML_LISTVIEWITEM

#define WINUI_XAML_LISTVIEWITEM
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/GridViewItemPresenter/GridViewItemPresenter.cpp"
#undef WINUI_XAML_LISTVIEWITEM
}

#endif

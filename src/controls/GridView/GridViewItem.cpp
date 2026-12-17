// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LISTVIEWITEM)
    GridViewItem::Visual GridViewItem::default_content()
    {
        auto owner = selector.get().try_as<Controls::ListViewBase>();
        auto pad = resource(L"GridViewItemPadding");
        auto value = pad ? unbox_value_or<Xaml::Thickness>(*pad, {}) : Xaml::Thickness{ 12, 8, 12, 8 };
        if (owner && owner.SelectionMode() == Mode::Multiple && owner.IsMultiSelectCheckBoxEnabled()) value.Left += 24;
        update(PaddingDescriptor, Source::Inherited, box_value(value));
        return SelectorItem::default_content();
    }

    void GridViewItem::update_state(bool transitions) { item_states(*this, transitions); }

    void GridViewItem::paint(Surface& surface, Rect const& bounds, double opacity)
    {
        SelectorItem::paint(surface, bounds, opacity);
        paint_item(*this, surface, bounds, opacity);
    }
#elif defined(WINUI_XAML_LISTVIEWDRAG)
    void GridViewItem::OnPointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        SelectorItem::OnPointerPressed(e);
        if (auto view = selector.get().try_as<Controls::ListViewBase>(); view && pressed)
            get_self<ListViewBase>(view)->watch_press(view.IndexFromContainer(self()), e);
    }
#elif defined(WINUI_XAML_LISTVIEWSELECTION)
    void GridViewItem::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (auto view = selector.get().try_as<Controls::ListViewBase>())
            get_self<ListViewBase>(view)->OnKeyDown(args);
    }
#else
#include "Controls.GridViewItem.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    GridViewItem::Settings GridViewItem::TemplateSettings()
    {
            if (!settings.get()) settings.set(make_self<SettingsImpl>().as<Settings>());
            return settings.get();
        }

    void GridViewItem::drag_count(int32_t count)
    {
            get_self<SettingsImpl>(TemplateSettings())->update(SettingsImpl::DragItemsCountDescriptor,
                Source::Inherited, box_value(count));
            update_state(true);
        }

    GridViewItem::Peer GridViewItem::OnCreateAutomationPeer()
    {
            return Automation::Peers::GridViewItemAutomationPeer(self().as<Controls::GridViewItem>());
        }

    bool GridViewItem::pointer_over() const { return pointerOver; }

    bool GridViewItem::is_pressed() const { return pressed; }
}
#endif

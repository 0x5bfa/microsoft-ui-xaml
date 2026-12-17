// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LISTVIEWITEM)
    Xaml::Thickness ListViewItemPresenter::inset()
    {
        auto p = ListViewItemPresenterPadding();
        auto m = ContentMargin();
        return { p.Left + m.Left, p.Top + m.Top, p.Right + m.Right, p.Bottom + m.Bottom };
    }

    void ListViewItemPresenter::paint(Surface& surface, Rect const& bounds, double opacity)
    {
        ContentPresenter::paint(surface, bounds, opacity);
        for (auto current = visual_parent(); current; current = node(current).visual_parent())
            if (auto row = current.try_as<Controls::ListViewItem>())
            {
                draw_item(*this, *get_self<Controls::implementation::ListViewItem>(row), surface, bounds, opacity);
                break;
            }
    }
#else
#include "Controls.Primitives.ListViewItemPresenter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    bool ListViewItemPresenter::DefaultSelectionCheckMarkVisualEnabled() { return true; }

    bool ListViewItemPresenter::DefaultSelectionIndicatorVisualEnabled() { return true; }

    double ListViewItemPresenter::DefaultDisabledOpacity() { return .3; }

    double ListViewItemPresenter::DefaultDragOpacity() { return .8; }

    double ListViewItemPresenter::DefaultReorderHintOffset() { return 10; }

    Xaml::Thickness ListViewItemPresenter::DefaultSelectedBorderThickness() { return { 2, 2, 2, 2 }; }

    void ListViewItemPresenter::replaced(Property const& key, Object const& old, Object const& value)
    {
            ContentPresenter::replaced(key, old, value);
            if (&key == &ListViewItemPresenterHorizontalContentAlignmentDescriptor)
                update(HorizontalContentAlignmentDescriptor, Source::Inherited, value);
            if (&key == &ListViewItemPresenterVerticalContentAlignmentDescriptor)
                update(VerticalContentAlignmentDescriptor, Source::Inherited, value);
        }

    Xaml::HorizontalAlignment ListViewItemPresenter::DefaultListViewItemPresenterHorizontalContentAlignment() { return Xaml::HorizontalAlignment::Stretch; }

    Xaml::VerticalAlignment ListViewItemPresenter::DefaultListViewItemPresenterVerticalContentAlignment() { return Xaml::VerticalAlignment::Stretch; }
}
#endif

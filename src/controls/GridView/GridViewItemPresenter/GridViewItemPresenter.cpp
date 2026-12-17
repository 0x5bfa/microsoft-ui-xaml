// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LISTVIEWITEM)
    Xaml::Thickness GridViewItemPresenter::inset()
    {
        auto p = GridViewItemPresenterPadding();
        auto m = ContentMargin();
        return { p.Left + m.Left, p.Top + m.Top, p.Right + m.Right, p.Bottom + m.Bottom };
    }

    void GridViewItemPresenter::paint(Surface& surface, Rect const& bounds, double opacity)
    {
        ContentPresenter::paint(surface, bounds, opacity);
        for (auto current = visual_parent(); current; current = node(current).visual_parent())
            if (auto row = current.try_as<Controls::GridViewItem>())
            {
                draw_item(*this, *get_self<Controls::implementation::GridViewItem>(row), surface, bounds, opacity);
                break;
            }
    }
#else
#include "Controls.Primitives.GridViewItemPresenter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    bool GridViewItemPresenter::DefaultSelectionCheckMarkVisualEnabled() { return true; }

    double GridViewItemPresenter::DefaultDisabledOpacity() { return .3; }

    double GridViewItemPresenter::DefaultDragOpacity() { return .8; }

    double GridViewItemPresenter::DefaultReorderHintOffset() { return 16; }

    Xaml::Thickness GridViewItemPresenter::DefaultSelectedBorderThickness() { return { 2, 2, 2, 2 }; }

    void GridViewItemPresenter::replaced(Property const& key, Object const& old, Object const& value)
    {
            ContentPresenter::replaced(key, old, value);
            if (&key == &GridViewItemPresenterHorizontalContentAlignmentDescriptor)
                update(HorizontalContentAlignmentDescriptor, Source::Inherited, value);
            if (&key == &GridViewItemPresenterVerticalContentAlignmentDescriptor)
                update(VerticalContentAlignmentDescriptor, Source::Inherited, value);
        }

    Xaml::HorizontalAlignment GridViewItemPresenter::DefaultGridViewItemPresenterHorizontalContentAlignment() { return Xaml::HorizontalAlignment::Stretch; }

    Xaml::VerticalAlignment GridViewItemPresenter::DefaultGridViewItemPresenterVerticalContentAlignment() { return Xaml::VerticalAlignment::Stretch; }
}
#endif

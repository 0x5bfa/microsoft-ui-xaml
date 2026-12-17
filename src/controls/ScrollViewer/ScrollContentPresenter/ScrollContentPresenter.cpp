// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SCROLLVIEWER)
    ScrollContentPresenter::Size ScrollContentPresenter::MeasureOverride(Size const& size)
    {
        if (auto view = owner.get())
            return get_self<ScrollViewer>(view)->measure_content(Content().try_as<Visual>(), size, horizontal, vertical);
        return ContentPresenter::MeasureOverride(size);
    }

    ScrollContentPresenter::Size ScrollContentPresenter::ArrangeOverride(Size const& size)
    {
        if (auto view = owner.get())
            return get_self<ScrollViewer>(view)->arrange_content(Content().try_as<Visual>(), size);
        return ContentPresenter::ArrangeOverride(size);
    }

    ScrollContentPresenter::Rect ScrollContentPresenter::MakeVisible(Visual const& visual, Rect const& rectangle)
    {
        if (!visual) throw hresult_invalid_argument();
        auto rect = visual.TransformToVisual(self()).TransformBounds(rectangle);
        if (auto view = owner.get())
        {
            auto dx = rect.X < 0 ? rect.X : std::max(0.f, rect.X + rect.Width - bounds.Width);
            auto dy = rect.Y < 0 ? rect.Y : std::max(0.f, rect.Y + rect.Height - bounds.Height);
            auto x = HorizontalOffset(), y = VerticalOffset();
            view.ChangeView(x + dx, y + dy, nullptr, true);
            rect.X -= float(HorizontalOffset() - x);
            rect.Y -= float(VerticalOffset() - y);
        }
        return rect;
    }
#else
#include "Controls.ScrollContentPresenter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollContentPresenter::Object ScrollContentPresenter::ScrollOwner() { return owner.get(); }

    void ScrollContentPresenter::ScrollOwner(Object const& value) { owner = value.try_as<Controls::ScrollViewer>(); }

    bool ScrollContentPresenter::CanHorizontallyScroll() { return horizontal; }

    void ScrollContentPresenter::CanHorizontallyScroll(bool value) { horizontal = value; InvalidateMeasure(); }

    bool ScrollContentPresenter::CanVerticallyScroll() { return vertical; }

    void ScrollContentPresenter::CanVerticallyScroll(bool value) { vertical = value; InvalidateMeasure(); }

    double ScrollContentPresenter::ExtentWidth() { auto view = owner.get(); return view ? view.ExtentWidth() : 0.; }

    double ScrollContentPresenter::ExtentHeight() { auto view = owner.get(); return view ? view.ExtentHeight() : 0.; }

    double ScrollContentPresenter::ViewportWidth() { auto view = owner.get(); return view ? view.ViewportWidth() : 0.; }

    double ScrollContentPresenter::ViewportHeight() { auto view = owner.get(); return view ? view.ViewportHeight() : 0.; }

    double ScrollContentPresenter::HorizontalOffset() { auto view = owner.get(); return view ? view.HorizontalOffset() : 0.; }

    double ScrollContentPresenter::VerticalOffset() { auto view = owner.get(); return view ? view.VerticalOffset() : 0.; }

    void ScrollContentPresenter::SetVerticalOffset(double y) { if (auto view = owner.get()) view.ScrollToVerticalOffset(y); }

    void ScrollContentPresenter::SetHorizontalOffset(double x) { if (auto view = owner.get()) view.ScrollToHorizontalOffset(x); }

    void ScrollContentPresenter::LineUp() { SetVerticalOffset(VerticalOffset() - 16); }

    void ScrollContentPresenter::LineDown() { SetVerticalOffset(VerticalOffset() + 16); }

    void ScrollContentPresenter::LineLeft() { SetHorizontalOffset(HorizontalOffset() - 16); }

    void ScrollContentPresenter::LineRight() { SetHorizontalOffset(HorizontalOffset() + 16); }

    void ScrollContentPresenter::PageUp() { SetVerticalOffset(VerticalOffset() - ViewportHeight()); }

    void ScrollContentPresenter::PageDown() { SetVerticalOffset(VerticalOffset() + ViewportHeight()); }

    void ScrollContentPresenter::PageLeft() { SetHorizontalOffset(HorizontalOffset() - ViewportWidth()); }

    void ScrollContentPresenter::PageRight() { SetHorizontalOffset(HorizontalOffset() + ViewportWidth()); }

    void ScrollContentPresenter::MouseWheelUp() { SetVerticalOffset(VerticalOffset() - 48); }

    void ScrollContentPresenter::MouseWheelDown() { SetVerticalOffset(VerticalOffset() + 48); }

    void ScrollContentPresenter::MouseWheelLeft() { SetHorizontalOffset(HorizontalOffset() - 48); }

    void ScrollContentPresenter::MouseWheelRight() { SetHorizontalOffset(HorizontalOffset() + 48); }
}
#endif

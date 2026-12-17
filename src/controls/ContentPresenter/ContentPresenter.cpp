// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INTERACTION)
    void ContentPresenter::refresh_content()
    {
        auto next = content_visual(Content(), ContentTemplate(), ContentTemplateSelector(), self());
        auto old = presented.get();
        if (old == next) return;
        if (next) validate_child(next);
        presented.set(next);
        if (old) orphan(old);
        if (next) adopt(next);
        InvalidateMeasure();
    }
#elif defined(WINUI_XAML_LAYOUTCONTROLS_1)
    Xaml::Thickness ContentPresenter::inset() { return add(Padding(), BorderThickness()); }
#elif defined(WINUI_XAML_LAYOUTCONTROLS_2)
    void ContentPresenter::paint(Surface& dst, Rect const& r, double alpha)
    {
        dst.box(r, Background(), BorderBrush(), BorderThickness(), alpha, CornerRadius(), BackgroundSizing());
    }
#else
#include "Controls.ContentPresenter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ContentPresenter::Visuals ContentPresenter::children()
    {
            if (auto child = presented.get()) return { child };
            return {};
        }

    Xaml::BrushTransition ContentPresenter::BackgroundTransition() { return backgroundTransition; }

    void ContentPresenter::BackgroundTransition(Xaml::BrushTransition const& value) { backgroundTransition = value; }

    void ContentPresenter::OnContentTemplateChanged(Xaml::DataTemplate const&, Xaml::DataTemplate const&) {}

    void ContentPresenter::OnContentTemplateSelectorChanged(Controls::DataTemplateSelector const&, Controls::DataTemplateSelector const&) {}

    void ContentPresenter::replacing(Property const& key, Object const& old, Object const& next)
    {
            FrameworkElement::replacing(key, old, next);
            if (&key == &ContentDescriptor && !ContentTemplate() && !ContentTemplateSelector())
                if (auto child = next.try_as<Visual>()) validate_child(child);
        }

    void ContentPresenter::replaced(Property const& key, Object const& old, Object const& next)
    {
            FrameworkElement::replaced(key, old, next);
            if (&key == &ContentDescriptor || &key == &ContentTemplateDescriptor || &key == &ContentTemplateSelectorDescriptor)
                refresh_content();
            if (&key == &ContentTemplateDescriptor)
                overridable().OnContentTemplateChanged(old.try_as<Xaml::DataTemplate>(), next.try_as<Xaml::DataTemplate>());
            if (&key == &ContentTemplateSelectorDescriptor)
                overridable().OnContentTemplateSelectorChanged(old.try_as<Controls::DataTemplateSelector>(), next.try_as<Controls::DataTemplateSelector>());
        }
}
#endif

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INTERACTION_1)
    Xaml::UIElement ContentControl::default_content()
    {
        return content_visual(Content(), ContentTemplate(), ContentTemplateSelector(), self());
    }
#elif defined(WINUI_XAML_INTERACTION_2)
    void ContentControl::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (applied && !Template() && (&key == &ContentDescriptor ||
            &key == &ContentTemplateDescriptor || &key == &ContentTemplateSelectorDescriptor))
            template_child(default_content());
        if (&key == &ContentDescriptor) overridable().OnContentChanged(old, next);
        if (&key == &ContentTemplateDescriptor)
            overridable().OnContentTemplateChanged(old.try_as<Xaml::DataTemplate>(), next.try_as<Xaml::DataTemplate>());
        if (&key == &ContentTemplateSelectorDescriptor)
            overridable().OnContentTemplateSelectorChanged(old.try_as<Controls::DataTemplateSelector>(), next.try_as<Controls::DataTemplateSelector>());
    }
#else
#include "Controls.ContentControl.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ContentControl::Visual ContentControl::ContentTemplateRoot() { return visual.get(); }

    void ContentControl::OnContentChanged(Object const&, Object const&) {}

    void ContentControl::OnContentTemplateChanged(Xaml::DataTemplate const&, Xaml::DataTemplate const&) {}

    void ContentControl::OnContentTemplateSelectorChanged(Controls::DataTemplateSelector const&, Controls::DataTemplateSelector const&) {}
}
#endif

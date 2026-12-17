// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONS)
    void IconSourceElement::replaced(Property const& key, Object const& old, Object const& next)
    {
        IconElement::replaced(key, old, next);
        if (&key == &IconSourceDescriptor)
            set_child(next ? next.as<Controls::IconSource>().CreateIconElement() : nullptr);
        if (&key == &ForegroundDescriptor || &key == &IconSourceDescriptor)
            if (auto icon = child.get().try_as<Controls::IconElement>())
            {
                auto source = IconSource();
                icon.Foreground(Foreground() ? Foreground() : source.Foreground());
            }
    }
#else
#include "Controls.IconSourceElement.factory.g.inl"
#endif

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONS)
    void ImageIcon::prepare()
    {
        IconElement::prepare();
        auto image = child.get().try_as<Controls::Image>();
        if (!image)
        {
            image = Controls::Image();
            set_child(image);
        }
        image.Source(Source());
    }
#else
#include "Controls.ImageIcon.factory.g.inl"
#endif

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONS)
    AnimatedIconSource::Identifier AnimatedIconSource::GetIconElementPropertyCore(Identifier const& key)
    {
        if (key == SourceProperty()) return Controls::AnimatedIcon::SourceProperty();
        if (key == FallbackIconSourceProperty()) return Controls::AnimatedIcon::FallbackIconSourceProperty();
        if (key == MirroredWhenRightToLeftProperty()) return Controls::AnimatedIcon::MirroredWhenRightToLeftProperty();
        return IconSource::GetIconElementPropertyCore(key);
    }
#else
#include "Controls.AnimatedIconSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::IconElement AnimatedIconSource::CreateIconElementCore() { return Controls::AnimatedIcon(); }
}
#endif

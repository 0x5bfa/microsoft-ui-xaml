// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.TextPointer.g.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct TextPointer : TextPointerT<TextPointer>
    {
        using Direction = Documents::LogicalDirection;
        using Rect = winrt::Windows::Foundation::Rect;
        TextPointer(Xaml::DependencyObject const& object, Xaml::FrameworkElement const& owner,
            int32_t position, Direction affinity) : parent(object), visual(owner), offset(position), direction(affinity) {}
        Xaml::DependencyObject Parent() { return parent.get(); }
        Xaml::FrameworkElement VisualParent() { return visual.get(); }
        int32_t Offset() { return offset; }
        Direction LogicalDirection() { return direction; }
        Documents::TextPointer GetPositionAtOffset(int32_t delta, Direction affinity);
        Rect GetCharacterRect(Direction affinity);
    private:
        weak_ref<Xaml::DependencyObject> parent;
        weak_ref<Xaml::FrameworkElement> visual;
        int32_t offset;
        Direction direction;
    };
}

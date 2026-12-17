// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TEXTSELECTION)
    Documents::TextPointer TextPointer::GetPositionAtOffset(int32_t delta, Direction affinity)
    {
        auto owner = VisualParent();
        auto block = mux::runtime::text_view(owner);
        int64_t index = int64_t(offset) + delta;
        if (!block || index < 0 || index > block->content().end()) return nullptr;
        return block->pointer(int32_t(index), affinity);
    }

    TextPointer::Rect TextPointer::GetCharacterRect(Direction affinity)
    {
        auto owner = VisualParent();
        if (auto block = mux::runtime::text_view(owner)) return block->character(offset, affinity);
        return {};
    }
#else
#include "Documents.TextPointer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    TextPointer::TextPointer(Xaml::DependencyObject const& object, Xaml::FrameworkElement const& owner,
            int32_t position, Direction affinity) : parent(object), visual(owner), offset(position), direction(affinity) {}

    Xaml::DependencyObject TextPointer::Parent() { return parent.get(); }

    Xaml::FrameworkElement TextPointer::VisualParent() { return visual.get(); }

    int32_t TextPointer::Offset() { return offset; }

    TextPointer::Direction TextPointer::LogicalDirection() { return direction; }
}
#endif

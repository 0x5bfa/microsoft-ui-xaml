// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlock.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlockOverflow.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.h"
#include "xaml/Microsoft.UI.Xaml.Documents/InlineCollection/InlineCollection.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Documents/TextElement/TextElement.h"
#include "xaml/Microsoft.UI.Xaml.Documents/TextPointer/TextPointer.h"

namespace mux::runtime
{
    using Text = xaml::Controls::implementation::TextBlock;

    static Text* text_view(xaml::FrameworkElement const& view)
    {
        if (auto block = view.try_as<xaml::Controls::TextBlock>()) return winrt::get_self<Text>(block);
        if (auto rich = view.try_as<xaml::Controls::RichTextBlock>())
            return winrt::get_self<Text>(winrt::get_self<xaml::Controls::implementation::RichTextBlock>(rich)->presenter());
        return nullptr;
    }

    void text_changed(xaml::FrameworkElement const& view)
    {
        if (auto rich = view.try_as<xaml::Controls::RichTextBlock>())
            winrt::get_self<xaml::Controls::implementation::RichTextBlock>(rich)->refresh_text();
        else if (auto block = text_view(view)) block->refresh_text();
    }
}

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
#define WINUI_XAML_TEXTSELECTION
#include "xaml/Microsoft.UI.Xaml.Documents/TextPointer/TextPointer.cpp"
#undef WINUI_XAML_TEXTSELECTION
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Collection = Documents::implementation::InlineCollection;

#define WINUI_XAML_FROM_TEXTSELECTION
#include "xaml/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.cpp"
#undef WINUI_XAML_FROM_TEXTSELECTION
}

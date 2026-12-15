// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlock.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlockOverflow.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.mux.h"
#include "runtime/Microsoft.UI.Xaml.Documents/InlineCollection/InlineCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Documents/TextElement/TextElement.mux.h"
#include "runtime/Microsoft.UI.Xaml.Documents/TextPointer/TextPointer.mux.h"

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
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Collection = Documents::implementation::InlineCollection;

    Documents::InlineCollection TextBlock::Inlines()
    {
        if (!inlines.get())
        {
            auto list = make_self<Collection>();
            auto text = Text();
            if (!text.empty())
            {
                Documents::Run run;
                run.Text(text);
                list->Append(run);
            }
            list->attach(self());
            inlines.set(list.as<Documents::InlineCollection>());
            refresh_text();
        }
        return inlines.get();
    }

    void TextBlock::refresh_text()
    {
        if (synchronizing) return;
        mux::runtime::TextContent next;
        for (auto const& item : Inlines()) next.append(item);
        display(std::move(next));
    }

    void TextBlock::display(mux::runtime::TextContent&& next)
    {
        auto value = hstring(next.text);
        document = std::move(next);
        layout = nullptr;
        if (Text() != value)
        {
            synchronizing = true;
            struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ synchronizing };
            update(TextDescriptor, Source::Local, box_value(value));
        }
        else InvalidateMeasure();
    }

    mux::runtime::TextContent const& TextBlock::content()
    {
        if (!document) Inlines();
        return *document;
    }

    TextBlock::Position TextBlock::pointer(int32_t offset, Affinity direction)
    {
        auto root = view();
        Xaml::DependencyObject parent = root;
        auto const& value = content();
        if (offset < 0 || offset > value.end()) return nullptr;
        for (auto const& section : value.sections)
            if (auto element = section.element.get())
            {
                auto node = get_self<Documents::implementation::TextElement>(element);
                if (offset > node->first && offset < node->last) parent = element;
            }
        return make<Documents::implementation::TextPointer>(parent, root, offset, direction);
    }

    TextBlock::Rect TextBlock::character(int32_t symbol, Affinity affinity)
    {
        auto position = content().index(symbol);
        BOOL trailing = affinity == Affinity::Backward && position;
        DWRITE_HIT_TEST_METRICS hit{};
        float x{}, y{};
        check_hresult(text_layout()->HitTestTextPosition(position - trailing, trailing, &x, &y, &hit));
        auto pad = Padding();
        return { x + float(pad.Left), y + float(pad.Top), 0, hit.height };
    }

    TextBlock::Position TextBlock::hit_text(winrt::Windows::Foundation::Point pt, Documents::Hyperlink* link)
    {
        auto const& value = content();
        auto pad = Padding();
        DWRITE_HIT_TEST_METRICS hit{};
        BOOL trailing{}, inside{};
        check_hresult(text_layout()->HitTestPoint(pt.X - float(pad.Left), pt.Y - float(pad.Top), &trailing, &inside, &hit));
        if (inside && link)
        {
            for (auto const& section : value.sections)
            {
                auto range = section.range;
                if (hit.textPosition >= range.startPosition && hit.textPosition - range.startPosition < range.length)
                    if (auto target = section.element.get().try_as<Documents::Hyperlink>()) { *link = target; break; }
            }
        }
        return pointer(value.position(hit.textPosition + (trailing ? hit.length : 0)),
            trailing ? Affinity::Backward : Affinity::Forward);
    }

    void TextBlock::Select(Position const& a, Position const& b)
    {
        if (!a || !b || a.VisualParent() != view() || b.VisualParent() != view()) throw hresult_invalid_argument();
        auto const& value = content();
        auto low = std::min(a.Offset(), b.Offset()), high = std::max(a.Offset(), b.Offset());
        if (low < 0 || high > value.end()) throw hresult_invalid_argument();

        // The source stores the document selection, including selections made
        // with the pointer or keyboard inside an overflow presenter.
        if (auto overflow = visual_parent().try_as<Controls::RichTextBlockOverflow>())
        {
            auto part = get_self<RichTextBlockOverflow>(overflow);
            if (auto source = part->source.get(); source && !part->dirty)
            {
                auto primary = get_self<RichTextBlock>(source)->presenter();
                auto text = get_self<TextBlock>(primary);
                auto const& document = text->content();
                auto limit = overflow.OverflowContentTarget() ? part->last : uint32_t(document.text.size());
                auto first = document.position(std::min(limit, part->first + value.index(low)));
                auto last = document.position(std::min(limit, part->first + value.index(high)));
                text->Select(text->pointer(first, Affinity::Forward), text->pointer(last, Affinity::Backward));
                return;
            }
        }

        select_local(low, high);
        auto source = owner.get().try_as<Controls::RichTextBlock>();
        if (!source) return;
        for (auto next = source.OverflowContentTarget(); next; next = next.OverflowContentTarget())
        {
            auto part = get_self<RichTextBlockOverflow>(next);
            auto current = part->body.get();
            if (!current || part->dirty) continue;
            auto page = get_self<TextBlock>(current);
            auto const& local = page->content();
            auto limit = next.OverflowContentTarget() ? part->last : part->first + uint32_t(local.text.size());
            auto translate = [&](int32_t symbol)
            {
                auto index = std::clamp(content().index(symbol), part->first, limit);
                return local.position(index - part->first);
            };
            page->select_local(translate(start), translate(end));
        }
    }

    void TextBlock::select_local(int32_t low, int32_t high)
    {
        if (low == start && high == end) return;
        auto const& value = content();
        start = low;
        end = high;
        auto offset = value.index(start);
        auto selected = hstring(std::wstring_view(value.text).substr(offset, value.index(end) - offset));
        update(SelectedTextDescriptor, Source::Inherited, box_value(selected));
        InvalidateMeasure();
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        raise<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.TextBlock.SelectionChanged",
            self(), args.as<Xaml::RoutedEventArgs>());
        raise_text_event(Automation::Peers::AutomationEvents::TextPatternOnTextSelectionChanged);
    }

    void TextBlock::CopySelectionToClipboard()
    {
        auto text = SelectedText();
        if (text.empty()) return;
        namespace data = winrt::Windows::ApplicationModel::DataTransfer;
        data::DataPackage package;
        package.SetText(text);
        data::Clipboard::SetContent(package);
    }
}

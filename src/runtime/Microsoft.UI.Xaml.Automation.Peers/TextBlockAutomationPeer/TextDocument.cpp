// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/TextBlockAutomationPeer/TextBlockAutomationPeer.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/RichTextBlockAutomationPeer/RichTextBlockAutomationPeer.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/RichTextBlockOverflowAutomationPeer/RichTextBlockOverflowAutomationPeer.h"
#include "runtime/Microsoft.UI.Xaml.Documents/Hyperlink/Hyperlink.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlock.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlockOverflow.h"
#include <UIAutomation.h>
#include <cwctype>

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    namespace
    {
        using Peer = Peers::AutomationPeer;
        using Raw = Automation::Provider::IRawElementProviderSimple;
        using Range = Automation::Provider::ITextRangeProvider;
        using Provider = Automation::Provider::ITextProvider;
        using Endpoint = Automation::Text::TextPatternRangeEndpoint;
        using Unit = Automation::Text::TextUnit;
        using Point = winrt::Windows::Foundation::Point;
        using Rect = winrt::Windows::Foundation::Rect;
        using Object = mux::runtime::Object;
        using Node = Xaml::implementation::UIElement;
        using Presenter = Controls::implementation::TextBlock;
        using Rich = Controls::implementation::RichTextBlock;
        using Overflow = Controls::implementation::RichTextBlockOverflow;
        using Affinity = Documents::LogicalDirection;
        using Link = Documents::Hyperlink;
        using AP = Automation::AutomationProperties;
        using Content = mux::runtime::TextContent;

        struct Span
        {
            int32_t first{}, last{};

            Span clipped(int32_t low, int32_t high) const
            {
                return { std::clamp(first, low, high), std::clamp(last, low, high) };
            }

            bool overlaps(Span other) const { return first < other.last && last > other.first; }
        };

        Span extent(Content::Section const& section)
        {
            auto start = int32_t(section.range.startPosition);
            return { start, start + int32_t(section.range.length) };
        }

        Rect intersect(Rect a, Rect b)
        {
            auto right = std::min(a.X + a.Width, b.X + b.Width);
            auto bottom = std::min(a.Y + a.Height, b.Y + b.Height);
            a.X = std::max(a.X, b.X);
            a.Y = std::max(a.Y, b.Y);
            return { a.X, a.Y, std::max(0.f, right - a.X), std::max(0.f, bottom - a.Y) };
        }

        // Range endpoints are UTF-16 offsets in the complete document. Only the
        // layout is local to an overflow. TextPointer offsets also count tags.
        struct View : Span
        {
            Peer peer{ nullptr };
            Xaml::UIElement owner{ nullptr };
            Controls::RichTextBlock master{ nullptr };
            Controls::TextBlock source{ nullptr }, body{ nullptr };
            Presenter* text{};
            Presenter* page{};
            POINT origin{};
            double scale{ 1 };

            explicit View(Peer const& current) : peer(current)
            {
                if (peer) owner = get_self<AutomationPeer>(peer)->owner.get();
                if (!owner) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
                auto overflow = owner.try_as<Controls::RichTextBlockOverflow>();
                master = overflow ? overflow.ContentSource() : owner.try_as<Controls::RichTextBlock>();
                source = master ? get_self<Rich>(master)->presenter() : owner.try_as<Controls::TextBlock>();
                if (!source) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
                text = get_self<Presenter>(source);
                last = int32_t(content().text.size());
                body = source;
                if (overflow)
                {
                    auto part = get_self<Overflow>(overflow);
                    first = std::min(last, int32_t(part->first));
                    // The final view owns the remaining text even if some is clipped.
                    if (overflow.OverflowContentTarget()) last = std::clamp(int32_t(part->last), first, last);
                    body = part->body.get();
                    if (!body || part->dirty)
                    {
                        body = nullptr;
                        last = first;
                    }
                }
                else if (master && master.OverflowContentTarget() && body.RenderSize().Height > 0)
                {
                    last = std::min(last, int32_t(get_self<Rich>(master)->visible));
                }
                if (body) page = get_self<Presenter>(body);
                if (auto host = Node::node(owner).host(); host && host->window)
                {
                    check_bool(ClientToScreen(host->window, &origin));
                    scale = host->root.RasterizationScale();
                }
            }

            Content const& content() const { return text->content(); }
            bool selectable() const { return master ? master.IsTextSelectionEnabled() : source.IsTextSelectionEnabled(); }
            Raw raw(Peer const& child) const { return get_self<AutomationPeer>(peer)->ProviderFromPeer(child); }

            com_ptr<IDWriteTextLayout> layout() const
            {
                return page ? page->text_layout() : nullptr;
            }

            std::vector<DWRITE_LINE_METRICS> lines() const
            {
                if (!page || first == last) return {};
                auto value = layout();
                DWRITE_TEXT_METRICS metrics{};
                check_hresult(value->GetMetrics(&metrics));
                std::vector<DWRITE_LINE_METRICS> result(metrics.lineCount);
                UINT32 count{};
                check_hresult(value->GetLineMetrics(result.data(), metrics.lineCount, &count));
                result.resize(count);
                return result;
            }

            Rect clip() const
            {
                if (!body) return {};
                auto size = body.RenderSize();
                auto padding = body.Padding();
                auto value = layout();
                auto bounds = intersect({ 0, 0, size.Width, size.Height },
                    { float(padding.Left), float(padding.Top), value->GetMaxWidth(), value->GetMaxHeight() });
                auto result = body.TransformToVisual(nullptr).TransformBounds(bounds);
                if (auto root = owner.XamlRoot())
                {
                    if (!root.IsHostVisible()) return {};
                    result = intersect(result, { 0, 0, root.Size().Width, root.Size().Height });
                }
                for (Xaml::UIElement item = body; item; item = Node::node(item).visual_parent())
                {
                    if (item.Visibility() != Xaml::Visibility::Visible) return {};
                    auto& node = Node::node(item);
                    if (auto local = node.local_clip())
                        result = intersect(result, item.TransformToVisual(nullptr).TransformBounds(*local));
                    if (item.try_as<Controls::ScrollContentPresenter>() || item.try_as<Controls::Primitives::ScrollPresenter>())
                        result = intersect(result, node.absolute());
                }
                return result;
            }

            std::vector<DWRITE_HIT_TEST_METRICS> hits(Span range) const
            {
                if (!page || range.first >= range.last) return {};
                auto value = layout();
                auto padding = body.Padding();
                UINT32 count{};
                auto query = [&](DWRITE_HIT_TEST_METRICS* buffer, UINT32 capacity)
                {
                    return value->HitTestTextRange(range.first - first, range.last - range.first,
                        float(padding.Left), float(padding.Top), buffer, capacity, &count);
                };
                auto hr = query(nullptr, 0);
                if (hr != E_NOT_SUFFICIENT_BUFFER) check_hresult(hr);
                std::vector<DWRITE_HIT_TEST_METRICS> result(count);
                if (count) check_hresult(query(result.data(), count));
                result.resize(count);
                return result;
            }

            std::vector<Rect> rectangles(Span range) const
            {
                auto visible = clip();
                if (visible.Width <= 0 || visible.Height <= 0) return {};
                auto transform = body.TransformToVisual(nullptr);
                std::vector<Rect> result;
                for (auto const& hit : hits(range))
                {
                    if (hit.isTrimmed) continue;
                    auto box = intersect(visible, transform.TransformBounds({ hit.left, hit.top, hit.width, hit.height }));
                    if (box.Width > 0 && box.Height > 0) result.push_back(box);
                }
                return result;
            }

            int32_t position(Point point) const
            {
                if (!page || first == last) return first;
                auto hit = page->hit_text(point);
                return std::clamp(first + int32_t(page->content().index(hit.Offset())), first, last);
            }

            int32_t screen_position(Point screen) const
            {
                if (!body) return first;
                auto inverse = Node::node(body).try_inverse_world_transform();
                if (!inverse) throw hresult_invalid_argument();
                return position(inverse.TransformPoint({ float((screen.X - origin.x) / scale), float((screen.Y - origin.y) / scale) }));
            }

            Span selection() const
            {
                auto const& document = content();
                return Span{ int32_t(document.index(text->start)), int32_t(document.index(text->end)) }.clipped(first, last);
            }

            void select(Span range) const
            {
                if (!selectable()) throw hresult_error(HRESULT(UIA_E_NOTSUPPORTED));
                auto a = text->pointer(content().position(range.first), Affinity::Forward);
                auto b = text->pointer(content().position(range.last), Affinity::Backward);
                text->Select(a, b);
            }

            void scroll(Span range, bool top) const
            {
                if (!page) return;
                auto offset = (top ? range.first : range.last) - first;
                auto caret = page->character(page->content().position(offset), top ? Affinity::Forward : Affinity::Backward);
                for (auto item = page->visual_parent(); item; item = Node::node(item).visual_parent())
                {
                    if (auto viewer = item.try_as<Controls::ScrollViewer>())
                    {
                        auto rect = body.TransformToVisual(viewer).TransformBounds(caret);
                        auto x = viewer.HorizontalOffset();
                        auto y = viewer.VerticalOffset() + rect.Y;
                        if (!top) y += rect.Height - viewer.ViewportHeight();
                        auto left = x + rect.X;
                        viewer.ChangeView(std::clamp(x, left - std::max(0., viewer.ViewportWidth() - 1), left), y, nullptr, true);
                    }
                }
            }
        };

        struct LinkPeer : implements<LinkPeer, Automation::Provider::IInvokeProvider,
            Automation::Provider::ITextChildProvider, AutomationPeer, no_module_lock>
        {
            LinkPeer(View const& view, Link const& value) : link(value)
            {
                owner = view.owner;
                explicitParent = view.peer;
            }

            weak_ref<Link> link;

            Link element() const
            {
                auto value = link.get();
                if (!value || !explicitParent.get()) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
                return value;
            }

            Span location(View const& view) const
            {
                auto value = element();
                for (auto const& part : view.content().sections)
                    if (part.element.get() == value) return extent(part).clipped(view.first, view.last);
                throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
            }

            Type GetAutomationControlTypeCore() override { return Type::Hyperlink; }
            hstring GetClassNameCore() override { return L"Hyperlink"; }
            hstring GetAutomationIdCore() override { return AP::GetAutomationId(element()); }
            hstring GetHelpTextCore() override { return AP::GetHelpText(element()); }
            bool IsKeyboardFocusableCore() override { return element().IsTabStop() && IsEnabled(); }
            bool HasKeyboardFocusCore() override { return element().FocusState() != Xaml::FocusState::Unfocused; }
            void SetFocusCore() override { element().Focus(Xaml::FocusState::Programmatic); }
            collections::IVector<Peer> GetChildrenCore() override { return single_threaded_vector<Peer>(); }

            hstring GetNameCore() override
            {
                auto name = AP::GetName(element());
                if (!name.empty()) return name;
                View view(explicitParent.get());
                auto span = location(view);
                return hstring(std::wstring_view(view.content().text).substr(span.first, span.last - span.first));
            }

            Rect GetBoundingRectangleCore() override
            {
                View view(explicitParent.get());
                Rect result{};
                for (auto box : view.rectangles(location(view)))
                {
                    if (result.Width == 0) result = box;
                    else
                    {
                        auto x = std::min(result.X, box.X), y = std::min(result.Y, box.Y);
                        result = { x, y, std::max(result.X + result.Width, box.X + box.Width) - x,
                            std::max(result.Y + result.Height, box.Y + box.Height) - y };
                    }
                }
                return result;
            }

            Object GetPatternCore(Pattern const& kind) override
            {
                if (kind == Pattern::Invoke) return get_strong().as<Automation::Provider::IInvokeProvider>();
                if (kind == Pattern::TextChild) return get_strong().as<Automation::Provider::ITextChildProvider>();
                return AutomationPeer::GetPatternCore(kind);
            }

            void Invoke()
            {
                if (!IsEnabled()) throw hresult_error(UIA_E_ELEMENTNOTENABLED);
                get_self<Documents::implementation::Hyperlink>(element())->invoke();
            }

            Raw TextContainer() { return ProviderFromPeer(GetParent()); }
            Range TextRange()
            {
                auto pattern = GetParent().GetPattern(Pattern::Text).as<Automation::Provider::ITextProvider>();
                return pattern.RangeFromChild(ProviderFromPeer(get_strong().as<Peer>()));
            }
        };

        struct Child
        {
            Peer peer;
            Span span;
            bool hyperlink;
        };

        struct DocumentProvider : implements<DocumentProvider, Provider, non_agile>
        {
            explicit DocumentProvider(Peer const& value) : parent(value) {}
            weak_ref<Peer> parent;
            // Hyperlinks are not UIElements. Their peers use weak references to
            // the document and link and retain an identity across enumerations.
            std::vector<com_ptr<LinkPeer>> links;
            std::vector<weak_ref<Peer>> embedded;

            std::vector<Child> children(View const& view)
            {
                std::vector<Child> result;
                std::vector<com_ptr<LinkPeer>> current;
                std::vector<weak_ref<Peer>> controls;
                // An embedded control's OnCreateAutomationPeer may change the inlines.
                auto sections = view.content().sections;
                for (auto const& part : sections)
                {
                    auto span = extent(part).clipped(view.first, view.last);
                    if (span.first == span.last) continue;
                    auto element = part.element.get();
                    if (auto link = element.try_as<Link>())
                    {
                        auto old = std::find_if(links.begin(), links.end(), [&](auto const& item) { return item->link.get() == link; });
                        auto peer = old == links.end() ? make_self<LinkPeer>(view, link) : *old;
                        result.push_back({ peer.as<Peer>(), span, true });
                        current.push_back(std::move(peer));
                    }
                    else if (auto container = element.try_as<Documents::InlineUIContainer>())
                    {
                        auto child = container.Child();
                        if (!child) continue;
                        auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(child);
                        if (!peer) continue;
                        get_self<AutomationPeer>(peer)->SetParent(view.peer);
                        controls.emplace_back(peer);
                        result.push_back({ peer, span, false });
                    }
                }
                for (auto const& item : embedded)
                {
                    auto peer = item.get();
                    if (!peer || std::any_of(result.begin(), result.end(), [&](auto const& child) { return child.peer == peer; }))
                        continue;
                    auto previous = get_self<AutomationPeer>(peer);
                    if (previous->explicitParent.get() == view.peer) previous->explicitParent = {};
                }
                for (auto const& old : links)
                    if (std::find(current.begin(), current.end(), old) == current.end())
                    {
                        old->owner = {};
                        old->explicitParent = {};
                    }
                embedded = std::move(controls);
                links = std::move(current);
                return result;
            }

            Range range(View const& view, Span span);
            Range DocumentRange()
            {
                View view(parent.get());
                return range(view, view);
            }

            Automation::SupportedTextSelection SupportedTextSelection()
            {
                return View(parent.get()).selectable() ? Automation::SupportedTextSelection::Single :
                    Automation::SupportedTextSelection::None;
            }

            com_array<Range> GetSelection()
            {
                View view(parent.get());
                if (!view.selectable()) return {};
                return { range(view, view.selection()) };
            }

            com_array<Range> GetVisibleRanges()
            {
                View view(parent.get());
                auto clip = view.clip();
                if (clip.Width <= 0 || clip.Height <= 0) return {};
                auto transform = Node::node(view.body).try_inverse_world_transform();
                if (!transform) return {};
                auto local = transform.TransformBounds(clip);
                auto padding = view.body.Padding();
                DWRITE_TEXT_METRICS metrics{};
                check_hresult(view.layout()->GetMetrics(&metrics));
                auto left = float(padding.Left) + metrics.left;
                bool fullWidth = local.X <= left && local.X + local.Width >= left + metrics.width;
                auto y = float(padding.Top);
                auto start = view.first;
                auto const& sections = view.content().sections;
                std::vector<Range> visible;
                for (auto const& line : view.lines())
                {
                    if (start >= view.last || y >= local.Y + local.Height) break;
                    auto end = std::min(view.last, start + int32_t(line.length));
                    auto contentEnd = std::min(end, start + int32_t(line.length - line.newlineLength));
                    if (y + line.height > local.Y && line.height > 0)
                    {
                        // The leftmost and rightmost glyphs of a bidi line need
                        // not be the first and last characters in logical order.
                        // Keep line separators in the document, outside the visible range.
                        Span part{ start, contentEnd };
                        if ((!fullWidth || line.isTrimmed) && contentEnd != start)
                        {
                            float center = y + line.height / 2;
                            auto a = view.position({ local.X, center });
                            auto b = view.position({ local.X + local.Width, center });
                            part = Span{ std::min(a, b), std::max(a, b) }.clipped(start, contentEnd);
                        }
                        // Preserve the caret position on an empty line formed
                        // by an explicit LineBreak.
                        bool explicitBreak = part.first == part.last && line.length == line.newlineLength &&
                            std::any_of(sections.begin(), sections.end(), [start](auto const& section)
                            {
                                return int32_t(section.range.startPosition) == start &&
                                    section.element.get().template try_as<Documents::LineBreak>();
                            });
                        if (part.first != part.last || explicitBreak)
                            visible.push_back(range(view, part));
                    }
                    start = end;
                    y += line.height;
                }
                return { visible.begin(), visible.end() };
            }

            Range RangeFromChild(Raw const& raw)
            {
                View view(parent.get());
                auto peer = get_self<AutomationPeer>(view.peer)->PeerFromProvider(raw);
                for (auto const& child : children(view))
                {
                    if (child.peer != peer) continue;
                    auto span = child.span;
                    if (child.hyperlink)
                    {
                        if (view.body.MaxLines() > 0)
                        {
                            view.layout();
                            if (span.first >= view.first + int32_t(view.page->visible)) return nullptr;
                        }
                    }
                    else span.last = span.first; // Insertion point immediately before the embedded object.
                    return range(view, span);
                }
                throw hresult_invalid_argument();
            }

            Range RangeFromPoint(Point const& screenLocation)
            {
                View view(parent.get());
                auto offset = view.screen_position(screenLocation);
                return range(view, { offset, offset });
            }
        };

        // Never downcast a projected range supplied by a client. Its enclosing
        // element can be a hyperlink rather than the owner of the document.
        struct __declspec(uuid("C86F90F3-604D-469E-A228-10AA81A4512F")) IDocumentRange : ::IUnknown
        {
            virtual HRESULT STDMETHODCALLTYPE Endpoints(::IUnknown* document, int32_t* start, int32_t* end) noexcept = 0;
        };

        // Use DirectWrite for the effective font after nested spans have been
        // applied. The XAML tree supplies properties not stored in the layout.
        struct Format
        {
            hstring family;
            float size{};
            DWRITE_FONT_WEIGHT weight{};
            DWRITE_FONT_STYLE style{};
            DWRITE_FONT_STRETCH stretch{};
            BOOL underline{}, strike{};
            int32_t color{}, culture{};
            FontCapitals capitals{};
            FontVariants variants{};
            Link link{ nullptr };
            Thickness margin{};
            double indent{};

            bool operator==(Format const&) const = default;

            Format(View const& view, int32_t at)
            {
                margin = view.owner.as<Xaml::FrameworkElement>().Margin();
                auto index = std::min(at, std::max(view.first, view.last - 1));
                auto layout = view.layout();
                if (layout)
                {
                    auto local = UINT32(index - view.first);
                    UINT32 length{};
                    check_hresult(layout->GetFontFamilyNameLength(local, &length));
                    std::wstring name(length + 1, 0);
                    check_hresult(layout->GetFontFamilyName(local, name.data(), length + 1));
                    family = hstring(name.data(), length);
                    check_hresult(layout->GetFontSize(local, &size));
                    check_hresult(layout->GetFontWeight(local, &weight));
                    check_hresult(layout->GetFontStyle(local, &style));
                    check_hresult(layout->GetFontStretch(local, &stretch));
                    check_hresult(layout->GetUnderline(local, &underline));
                    check_hresult(layout->GetStrikethrough(local, &strike));
                    wchar_t locale[LOCALE_NAME_MAX_LENGTH]{};
                    check_hresult(layout->GetLocaleName(local, locale, LOCALE_NAME_MAX_LENGTH));
                    culture = int32_t(LocaleNameToLCID(locale, LOCALE_ALLOW_NEUTRAL_NAMES));
                }
                auto foreground = view.source.Foreground();
                if (view.master) indent = view.master.TextIndent();
                for (auto const& part : view.content().sections)
                {
                    auto bounds = extent(part);
                    if (index < bounds.first || index >= bounds.last) continue;
                    auto element = part.element.get();
                    if (!element) continue;
                    if (auto anchor = element.try_as<Link>()) link = anchor;
                    if (auto brush = element.Foreground()) foreground = brush;
                    if (auto paragraph = element.try_as<Documents::Paragraph>())
                    {
                        auto extra = paragraph.Margin();
                        margin.Left += extra.Left;
                        margin.Right += extra.Right;
                        margin.Top += extra.Top;
                        margin.Bottom += extra.Bottom;
                        indent += paragraph.TextIndent();
                    }
                    using Typography = Documents::Typography;
                    if (element.ReadLocalValue(Typography::CapitalsProperty()) != mux::runtime::unset_value())
                        capitals = Typography::GetCapitals(element);
                    if (element.ReadLocalValue(Typography::VariantsProperty()) != mux::runtime::unset_value())
                        variants = Typography::GetVariants(element);
                }
                if (auto solid = foreground.try_as<Media::SolidColorBrush>())
                {
                    auto rgb = solid.Color();
                    color = int32_t(RGB(rgb.R, rgb.G, rgb.B));
                }
            }

            Object attribute(View const& view, int32_t id) const
            {
                switch (id)
                {
                case UIA_CapStyleAttributeId: return box_value(int32_t(capitals));
                case UIA_CultureAttributeId: return box_value(culture);
                case UIA_FontNameAttributeId: return box_value(family);
                case UIA_FontSizeAttributeId: return box_value(double(size));
                case UIA_FontWeightAttributeId: return box_value(int32_t(weight));
                case UIA_ForegroundColorAttributeId:
                case UIA_StrikethroughColorAttributeId:
                case UIA_UnderlineColorAttributeId: return box_value(color);
                case UIA_HorizontalTextAlignmentAttributeId:
                    return box_value(int32_t(view.owner.as<Xaml::FrameworkElement>().HorizontalAlignment()));
                case UIA_IndentationFirstLineAttributeId: return box_value(indent);
                case UIA_IsHiddenAttributeId: return box_value(view.owner.Visibility() != Visibility::Visible);
                case UIA_IsItalicAttributeId: return box_value(style != DWRITE_FONT_STYLE_NORMAL);
                case UIA_IsReadOnlyAttributeId: return box_value(true);
                case UIA_IsSubscriptAttributeId: return box_value(variants == FontVariants::Subscript);
                case UIA_IsSuperscriptAttributeId: return box_value(variants == FontVariants::Superscript);
                case UIA_MarginBottomAttributeId: return box_value(margin.Bottom);
                case UIA_MarginLeadingAttributeId: return box_value(margin.Left);
                case UIA_MarginTopAttributeId: return box_value(margin.Top);
                case UIA_MarginTrailingAttributeId: return box_value(margin.Right);
                case UIA_StrikethroughStyleAttributeId:
                case UIA_UnderlineStyleAttributeId:
                    return box_value(int32_t((id == UIA_UnderlineStyleAttributeId ? underline : strike) ?
                        TextDecorationLineStyle_Single : TextDecorationLineStyle_None));
                case UIA_LinkAttributeId: return link;
                default: return nullptr;
                }
            }
        };

        std::vector<int32_t> section_stops(View const& view, Span range)
        {
            std::vector<int32_t> stops{ range.first, range.last };
            for (auto const& part : view.content().sections)
            {
                auto span = extent(part).clipped(range.first, range.last);
                if (span.first == span.last) continue;
                stops.push_back(span.first);
                stops.push_back(span.last);
            }
            std::sort(stops.begin(), stops.end());
            stops.erase(std::unique(stops.begin(), stops.end()), stops.end());
            return stops;
        }

        std::vector<int32_t> boundaries(View const& view, Unit unit)
        {
            std::vector<int32_t> result{ view.first };
            if (view.first == view.last) return result;
            auto const& text = view.content().text;
            switch (unit)
            {
            case Unit::Character:
            case Unit::Word:
            {
                auto layout = view.layout();
                UINT32 count{};
                auto hr = layout->GetClusterMetrics(nullptr, 0, &count);
                if (hr != E_NOT_SUFFICIENT_BUFFER) check_hresult(hr);
                std::vector<DWRITE_CLUSTER_METRICS> clusters(count);
                if (count) check_hresult(layout->GetClusterMetrics(clusters.data(), count, &count));
                auto pos = view.first;
                for (UINT32 i = 0; i < count; ++i)
                {
                    auto const& cluster = clusters[i];
                    pos += cluster.length;
                    if (pos >= view.last) break;
                    if (text[pos - 1] == L'\r' && text[pos] == L'\n') continue;
                    if (unit == Unit::Character || cluster.isNewline ||
                        ((cluster.isWhitespace || cluster.canWrapLineAfter) && !std::iswspace(text[pos])))
                        result.push_back(pos);
                }
                break;
            }
            case Unit::Format:
            {
                auto previous = Format(view, view.first);
                for (auto pos : section_stops(view, view))
                {
                    if (pos <= view.first || pos >= view.last) continue;
                    auto next = Format(view, pos);
                    if (next != previous) result.push_back(pos);
                    previous = std::move(next);
                }
                break;
            }
            case Unit::Line:
            {
                auto pos = view.first;
                for (auto const& line : view.lines())
                {
                    pos += int32_t(line.length);
                    if (pos >= view.last) break;
                    if (pos > result.back()) result.push_back(pos);
                }
                break;
            }
            case Unit::Paragraph:
                // A LineBreak does not start a new Paragraph. Plain TextBlocks
                // have only one paragraph regardless of their line count.
                if (view.master)
                    for (auto const& part : view.content().sections)
                    {
                        auto at = extent(part).first;
                        if (at > result.back() && at < view.last && part.element.get().try_as<Documents::Paragraph>())
                            result.push_back(at);
                    }
                break;
            case Unit::Page:
            case Unit::Document:
                // Each linked overflow exposes its own document.
                break;
            default: throw hresult_invalid_argument();
            }
            result.push_back(view.last);
            return result;
        }

        struct DocumentRangeImpl : implements<DocumentRangeImpl, Range, Automation::Provider::ITextRangeProvider2,
            IDocumentRange, non_agile>
        {
            com_ptr<DocumentProvider> provider;
            Raw container;
            Span span;

            DocumentRangeImpl(com_ptr<DocumentProvider> const& adapter, Raw const& owner, Span range) :
                provider(adapter), container(owner), span(range) {}

            View current()
            {
                View view(provider->parent.get());
                span = span.clipped(view.first, view.last);
                return view;
            }

            Range Clone()
            {
                auto view = current();
                return provider->range(view, span);
            }

            HRESULT STDMETHODCALLTYPE Endpoints(::IUnknown* document, int32_t* start, int32_t* end) noexcept final
            {
                if (!start || !end) return E_POINTER;
                try
                {
                    auto view = current();
                    if (document != view.peer.as<::IUnknown>().get()) return E_INVALIDARG;
                    *start = span.first;
                    *end = span.last;
                    return S_OK;
                }
                catch (...) { return to_hresult(); }
            }

            Span positions(Range const& other)
            {
                auto view = current();
                auto identity = other.try_as<IDocumentRange>();
                if (!identity) throw hresult_invalid_argument();
                Span result;
                check_hresult(identity->Endpoints(view.peer.as<::IUnknown>().get(), &result.first, &result.last));
                return result;
            }

            static int32_t endpoint(Span value, Endpoint edge)
            {
                if (edge == Endpoint::Start) return value.first;
                if (edge == Endpoint::End) return value.last;
                throw hresult_invalid_argument();
            }

            void set_endpoint(Endpoint edge, int32_t position)
            {
                if (edge == Endpoint::Start) span = { position, std::max(position, span.last) };
                else if (edge == Endpoint::End) span = { std::min(position, span.first), position };
                else throw hresult_invalid_argument();
            }

            bool Compare(Range const& other)
            {
                auto range = positions(other);
                return span.first == range.first && span.last == range.last;
            }

            int32_t CompareEndpoints(Endpoint edge, Range const& other, Endpoint target)
            {
                auto range = positions(other);
                return endpoint(span, edge) - endpoint(range, target);
            }

            void MoveEndpointByRange(Endpoint edge, Range const& other, Endpoint target)
            {
                set_endpoint(edge, endpoint(positions(other), target));
            }

            void ExpandToEnclosingUnit(Unit unit)
            {
                auto stops = boundaries(current(), unit);
                if (stops.size() < 2) return;
                auto end = std::upper_bound(stops.begin(), stops.end(), span.first);
                if (end == stops.end()) --end;
                span = { *std::prev(end), *end };
            }

            int32_t MoveEndpointByUnit(Endpoint edge, Unit unit, int32_t count)
            {
                if (!count) return 0;
                auto stops = boundaries(current(), unit);
                auto at = endpoint(span, edge);
                int64_t index = count > 0 ? std::upper_bound(stops.begin(), stops.end(), at) - stops.begin() - 1 :
                    std::lower_bound(stops.begin(), stops.end(), at) - stops.begin();
                auto dest = std::clamp<int64_t>(index + count, 0, int64_t(stops.size()) - 1);
                set_endpoint(edge, stops[size_t(dest)]);
                return int32_t(dest - index);
            }

            int32_t Move(Unit unit, int32_t count)
            {
                if (!count) return 0;
                auto stops = boundaries(current(), unit);
                if (stops.size() < 2) return 0;
                bool collapsed = span.first == span.last;
                int64_t index = collapsed && count < 0 ?
                    std::lower_bound(stops.begin(), stops.end(), span.first) - stops.begin() :
                    std::upper_bound(stops.begin(), stops.end(), span.first) - stops.begin() - 1;
                auto dest = std::clamp<int64_t>(index + count, 0, int64_t(stops.size()) - (collapsed ? 1 : 2));
                if (index == dest) return 0;
                span = { stops[size_t(dest)], stops[size_t(dest) + (collapsed ? 0 : 1)] };
                return int32_t(dest - index);
            }

            hstring GetText(int32_t maxLength)
            {
                if (maxLength < -1) throw hresult_invalid_argument();
                auto view = current();
                auto length = span.last - span.first;
                if (maxLength >= 0) length = std::min(length, maxLength);
                return hstring(std::wstring_view(view.content().text).substr(span.first, length));
            }

            Range FindText(hstring const& text, bool backward, bool ignoreCase)
            {
                auto view = current();
                if (span.first == span.last || text.empty()) return nullptr;
                auto flags = (backward ? FIND_FROMEND : FIND_FROMSTART) | (ignoreCase ? NORM_IGNORECASE : 0);
                int length{};
                auto index = FindNLSStringEx(LOCALE_NAME_USER_DEFAULT, flags, view.content().text.data() + span.first,
                    span.last - span.first, text.c_str(), int(text.size()), &length, nullptr, nullptr, 0);
                if (index < 0) return nullptr;
                auto start = span.first + index;
                return provider->range(view, { start, start + length });
            }

            Object GetAttributeValue(int32_t id)
            {
                auto view = current();
                auto value = Format(view, span.first).attribute(view, id);
                for (auto at : section_stops(view, span))
                {
                    if (at == span.first || at == span.last) continue;
                    if (!mux::runtime::same_item(value, Format(view, at).attribute(view, id)))
                        return mux::runtime::unset_value();
                }
                if (id == UIA_LinkAttributeId && value)
                {
                    for (auto const& part : view.content().sections)
                        if (part.element.get() == value) return provider->range(view, extent(part));
                    return nullptr;
                }
                return value;
            }

            Range FindAttribute(int32_t id, Object const& value, bool backward)
            {
                auto view = current();
                if (!value || span.first == span.last) return nullptr;
                Object expected = value;
                if (id == UIA_LinkAttributeId)
                {
                    auto other = positions(value.as<Range>());
                    expected = Format(view, other.first).link;
                    if (!expected) return nullptr;
                }
                auto stops = section_stops(view, span);
                std::optional<Span> match;
                for (size_t step = 1; step < stops.size(); ++step)
                {
                    auto i = backward ? stops.size() - step : step;
                    auto actual = Format(view, stops[i - 1]).attribute(view, id);
                    if (mux::runtime::same_item(expected, actual))
                    {
                        if (!match) match = Span{ stops[i - 1], stops[i] };
                        else if (backward) match->first = stops[i - 1];
                        else match->last = stops[i];
                    }
                    else if (match) break;
                }
                return match ? provider->range(view, *match) : nullptr;
            }

            void GetBoundingRectangles(com_array<double>& result)
            {
                auto view = current();
                std::vector<double> coordinates;
                for (auto r : view.rectangles(span))
                {
                    coordinates.insert(coordinates.end(), { view.origin.x + r.X * view.scale, view.origin.y + r.Y * view.scale,
                        r.Width * view.scale, r.Height * view.scale });
                }
                result = com_array<double>(coordinates.begin(), coordinates.end());
            }

            Raw GetEnclosingElement()
            {
                auto view = current();
                for (auto const& child : provider->children(view))
                    if (child.hyperlink && child.span.first <= span.first && child.span.last >= span.last &&
                        span.first < child.span.last) return view.raw(child.peer);
                return container;
            }

            com_array<Raw> GetChildren()
            {
                auto view = current();
                std::vector<Raw> children;
                if (span.first != span.last)
                    for (auto const& child : provider->children(view))
                    {
                        if (child.hyperlink && child.span.first <= span.first && span.last <= child.span.last) continue;
                        if (span.overlaps(child.span)) children.push_back(view.raw(child.peer));
                    }
                return { children.begin(), children.end() };
            }

            void Select()
            {
                auto view = current();
                view.select(span);
            }

            // A document has at most one continuous selection.
            void AddToSelection() { throw hresult_error(HRESULT(UIA_E_NOTSUPPORTED)); }
            void RemoveFromSelection() { throw hresult_error(HRESULT(UIA_E_NOTSUPPORTED)); }
            void ScrollIntoView(bool top) { auto view = current(); view.scroll(span, top); }
            void ShowContextMenu() { current().peer.ShowContextMenu(); }
        };

        Range DocumentProvider::range(View const& view, Span span)
        {
            return make<DocumentRangeImpl>(get_strong(), view.raw(view.peer), span.clipped(view.first, view.last));
        }
    }

    Automation::Provider::ITextProvider document_pattern(Peers::AutomationPeer const& peer, DocumentPattern& cache)
    {
        auto owner = get_self<AutomationPeer>(peer)->owner.get();
        if (!owner) return nullptr;
        if (auto overflow = owner.try_as<Controls::RichTextBlockOverflow>(); overflow && !overflow.ContentSource())
        {
            cache.set(nullptr);
            return nullptr;
        }
        auto pattern = cache.get();
        if (!pattern)
        {
            pattern = make<DocumentProvider>(peer);
            cache.set(pattern);
        }
        return pattern;
    }

    collections::IVector<Peers::AutomationPeer> document_children(Peers::AutomationPeer const& peer, DocumentPattern& cache)
    {
        auto result = single_threaded_vector<Peers::AutomationPeer>();
        if (auto pattern = document_pattern(peer, cache))
        {
            auto provider = get_self<DocumentProvider>(pattern);
            for (auto const& child : provider->children(View(peer))) result.Append(child.peer);
        }
        return result;
    }
}

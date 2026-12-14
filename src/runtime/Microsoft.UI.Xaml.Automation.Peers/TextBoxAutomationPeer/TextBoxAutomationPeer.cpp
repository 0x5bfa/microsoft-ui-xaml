// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/TextBoxAutomationPeer/TextBoxAutomationPeer.mux.h"
#include <winrt/Microsoft.UI.Text.h>
#include <UIAutomation.h>
#include <cwctype>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TextBox::Peer TextBox::OnCreateAutomationPeer()
    {
        if (protectedInput) return nullptr;
        return Automation::Peers::TextBoxAutomationPeer(self().as<Controls::TextBox>());
    }

    void TextBox::scroll_range(int32_t position, bool top)
    {
        if (auto viewer = scroller.get())
        {
            auto r = character(position, false);
            auto offset = viewer.TransformToVisual(self()).TransformPoint({});
            auto y = viewer.VerticalOffset() + r.Y - offset.Y;
            if (!top) y += r.Height - viewer.ViewportHeight();
            auto x = viewer.HorizontalOffset() + r.X - offset.X;
            viewer.ChangeView(std::clamp(viewer.HorizontalOffset(), x - std::max(0., viewer.ViewportWidth() - 1), x),
                y, nullptr, true);
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    namespace
    {
        using Editor = Controls::implementation::TextBox;
        using Range = Automation::Provider::ITextRangeProvider;
        using Raw = Automation::Provider::IRawElementProviderSimple;
        using Unit = Automation::Text::TextUnit;
        using Endpoint = Automation::Text::TextPatternRangeEndpoint;
        using Point = winrt::Windows::Foundation::Point;

        struct Screen
        {
            explicit Screen(Editor* editor)
            {
                if (auto host = editor->host(); host && host->window)
                {
                    ClientToScreen(host->window, &origin);
                    scale = host->root.RasterizationScale();
                }
            }
            POINT origin{};
            double scale{ 1 };
        };

        // Clients may supply ranges from other providers. Query our private interface before
        // reading an endpoint so an arbitrary ITextRangeProvider is never cast to this implementation.
        struct __declspec(uuid("934e6869-d8b8-4c92-9388-643262f712e9")) IEditorRange : ::IUnknown
        {
            virtual HRESULT STDMETHODCALLTYPE ReadEndpoint(Endpoint, int32_t*) noexcept = 0;
        };

        struct TextBoxRange : implements<TextBoxRange, Range, Automation::Provider::ITextRangeProvider2, IEditorRange>
        {
            TextBoxRange(Controls::TextBox const& editor, Raw const& parent, int32_t start, int32_t end) :
                owner(editor), enclosing(parent), first(start), last(end) {}

            Controls::TextBox editor()
            {
                auto control = owner.get();
                if (!control) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
                last = std::min(last, int32_t(control.Text().size()));
                first = std::min(first, last);
                return control;
            }

            Range range(int32_t a, int32_t b) { return make<TextBoxRange>(editor(), enclosing, a, b); }
            Range Clone() { editor(); return range(first, last); }
            Raw GetEnclosingElement() { return enclosing; }
            // Plain text has no embedded child elements.
            com_array<Raw> GetChildren() { return {}; }

            hstring GetText(int32_t limit)
            {
                if (limit < -1) throw hresult_invalid_argument();
                auto value = editor().Text();
                auto length = limit < 0 ? last - first : std::min(last - first, limit);
                return hstring(std::wstring_view(value).substr(first, length));
            }

            bool Compare(Range const& other)
            {
                if (!other || other.GetEnclosingElement() != enclosing) return false;
                return !CompareEndpoints(Endpoint::Start, other, Endpoint::Start) &&
                    !CompareEndpoints(Endpoint::End, other, Endpoint::End);
            }

            int32_t endpoint(Endpoint edge)
            {
                editor();
                return edge == Endpoint::Start ? first : last;
            }

            HRESULT STDMETHODCALLTYPE ReadEndpoint(Endpoint edge, int32_t* value) noexcept override
            {
                if (!value) return E_POINTER;
                try { *value = endpoint(edge); return S_OK; }
                catch (...) { return to_hresult(); }
            }

            int32_t other_endpoint(Range const& other, Endpoint edge)
            {
                if (!other || other.GetEnclosingElement() != enclosing) throw hresult_invalid_argument();
                auto identity = other.try_as<IEditorRange>();
                if (!identity) throw hresult_invalid_argument();
                int32_t position{};
                check_hresult(identity->ReadEndpoint(edge, &position));
                return position;
            }

            int32_t CompareEndpoints(Endpoint edge, Range const& other, Endpoint target)
            {
                return endpoint(edge) - other_endpoint(other, target);
            }

            void move_to(Endpoint edge, int32_t position)
            {
                if (edge == Endpoint::Start) { first = position; last = std::max(first, last); }
                else { last = position; first = std::min(first, last); }
            }

            void MoveEndpointByRange(Endpoint edge, Range const& other, Endpoint target)
            {
                move_to(edge, other_endpoint(other, target));
            }

            std::vector<int32_t> boundaries(Unit unit)
            {
                auto control = editor();
                auto value = control.Text();
                auto count = int32_t(value.size());
                std::vector<int32_t> result{ 0 };
                auto view = get_self<Editor>(control);
                if (unit == Unit::Format && view->richInput)
                    if (auto rich = view->richInput->owner.get())
                    {
                        auto doc = rich.Document();
                        for (int32_t at = 0; at < count;)
                        {
                            auto run = doc.GetRange(at, at + 1);
                            run.Expand(UI::Text::TextRangeUnit::CharacterFormat);
                            at = std::clamp(run.EndPosition(), at + 1, count);
                            result.push_back(at);
                        }
                        return result;
                    }
                float y{};
                if (unit == Unit::Line && count) y = view->character(0, false).Y;
                for (int32_t i = 1; i < count; ++i)
                {
                    auto before = value[i - 1], after = value[i];
                    if ((IS_HIGH_SURROGATE(before) && IS_LOW_SURROGATE(after)) || (before == L'\r' && after == L'\n')) continue;
                    if (unit == Unit::Character ||
                        (unit == Unit::Word && iswspace(before) && !iswspace(after)) ||
                        (unit == Unit::Paragraph && (before == L'\r' || before == L'\n'))) result.push_back(i);
                    else if (unit == Unit::Line)
                    {
                        auto current = view->character(i, false).Y;
                        if (current != y) result.push_back(i);
                        y = current;
                    }
                }
                if (count) result.push_back(count);
                return result;
            }

            void ExpandToEnclosingUnit(Unit unit)
            {
                auto stops = boundaries(unit);
                if (stops.size() == 1) return;
                auto end = std::upper_bound(stops.begin(), stops.end(), first);
                if (end == stops.end()) --end;
                last = *end;
                first = *std::prev(end);
            }

            int32_t MoveEndpointByUnit(Endpoint edge, Unit unit, int32_t count)
            {
                if (!count) return 0;
                auto stops = boundaries(unit);
                auto at = endpoint(edge);
                int64_t base = count > 0 ? std::upper_bound(stops.begin(), stops.end(), at) - stops.begin() - 1 :
                    std::lower_bound(stops.begin(), stops.end(), at) - stops.begin();
                auto dest = std::clamp<int64_t>(base + count, 0, int64_t(stops.size()) - 1);
                move_to(edge, stops[size_t(dest)]);
                return int32_t(dest - base);
            }

            int32_t Move(Unit unit, int32_t count)
            {
                if (!count) return 0;
                auto stops = boundaries(unit);
                if (stops.size() == 1) return 0;
                bool collapsed = first == last;
                int64_t index = std::upper_bound(stops.begin(), stops.end(), first) - stops.begin() - 1;
                auto dest = std::clamp<int64_t>(index + count, 0, int64_t(stops.size()) - (collapsed ? 1 : 2));
                first = stops[size_t(dest)];
                last = collapsed ? first : stops[size_t(dest + 1)];
                return int32_t(dest - index);
            }

            Range FindText(hstring const& text, bool backward, bool ignoreCase)
            {
                auto source = GetText(-1);
                if (text.empty() || source.empty()) return nullptr;
                auto flags = (backward ? FIND_FROMEND : FIND_FROMSTART) | (ignoreCase ? NORM_IGNORECASE : 0);
                int length{};
                auto offset = FindNLSStringEx(LOCALE_NAME_USER_DEFAULT, flags, source.c_str(), int(source.size()),
                    text.c_str(), int(text.size()), &length, nullptr, nullptr, 0);
                return offset < 0 ? nullptr : range(first + offset, first + offset + length);
            }

            mux::runtime::Object GetAttributeValue(int32_t id)
            {
                auto value = editor();
                if (auto sink = get_self<Editor>(value)->richInput)
                    if (auto rich = sink->owner.get())
                    {
                        using Effect = UI::Text::FormatEffect;
                        auto font = rich.Document().GetRange(first, last).CharacterFormat();
                        switch (id)
                        {
                        case UIA_FontNameAttributeId: return box_value(font.Name());
                        case UIA_FontWeightAttributeId: return box_value(font.Weight());
                        case UIA_FontSizeAttributeId: return box_value(double(font.Size()));
                        case UIA_IsItalicAttributeId: return box_value(font.Italic() == Effect::On);
                        case UIA_IsHiddenAttributeId: return box_value(font.Hidden() == Effect::On || rich.Visibility() != Xaml::Visibility::Visible);
                        case UIA_IsSubscriptAttributeId: return box_value(font.Subscript() == Effect::On);
                        case UIA_IsSuperscriptAttributeId: return box_value(font.Superscript() == Effect::On);
                        case UIA_IsReadOnlyAttributeId: return box_value(rich.IsReadOnly() || font.ProtectedText() == Effect::On);
                        case UIA_StrikethroughStyleAttributeId:
                            return box_value(int32_t(font.Strikethrough() == Effect::On ? TextDecorationLineStyle_Single : TextDecorationLineStyle_None));
                        case UIA_UnderlineStyleAttributeId:
                            return box_value(int32_t(font.Underline() > UI::Text::UnderlineType::None ?
                                TextDecorationLineStyle_Single : TextDecorationLineStyle_None));
                        case UIA_ForegroundColorAttributeId:
                        case UIA_BackgroundColorAttributeId:
                        {
                            auto c = id == UIA_ForegroundColorAttributeId ? font.ForegroundColor() : font.BackgroundColor();
                            return box_value(int32_t(RGB(c.R, c.G, c.B)));
                        }
                        }
                    }
                switch (id)
                {
                case UIA_IsReadOnlyAttributeId: return box_value(value.IsReadOnly());
                case UIA_IsHiddenAttributeId: return box_value(value.Visibility() != Xaml::Visibility::Visible);
                case UIA_FontSizeAttributeId: return box_value((value.FontSize() > 0 ? value.FontSize() : 14.) * .75);
                case UIA_FontWeightAttributeId: return box_value(int32_t(value.FontWeight().Weight ? value.FontWeight().Weight : 400));
                case UIA_FontNameAttributeId: return box_value(value.FontFamily() ? value.FontFamily().Source() : hstring(L"Segoe UI"));
                case UIA_IsItalicAttributeId: return box_value(value.FontStyle() == winrt::Windows::UI::Text::FontStyle::Italic);
                case UIA_ForegroundColorAttributeId:
                case UIA_BackgroundColorAttributeId:
                {
                    auto brush = id == UIA_ForegroundColorAttributeId ? value.Foreground() : value.Background();
                    if (auto color = brush.try_as<Media::SolidColorBrush>())
                    {
                        auto c = color.Color();
                        return box_value(int32_t(RGB(c.R, c.G, c.B)));
                    }
                    break;
                }
                }
                return nullptr;
            }

            Range FindAttribute(int32_t id, mux::runtime::Object const& value, bool backward)
            {
                if (get_self<Editor>(editor())->richInput && first < last)
                {
                    auto stops = boundaries(Unit::Format);
                    auto low = last, high = first;
                    for (size_t i = 1; i < stops.size(); ++i)
                    {
                        auto index = backward ? stops.size() - i : i;
                        auto begin = std::max(first, stops[index - 1]);
                        auto end = std::min(last, stops[index]);
                        if (begin >= end) continue;
                        auto actual = range(begin, end).GetAttributeValue(id);
                        if (actual && mux::runtime::same_item(actual, value))
                        {
                            low = std::min(low, begin);
                            high = std::max(high, end);
                        }
                        else if (low < high) break;
                    }
                    return low < high ? range(low, high) : nullptr;
                }
                auto actual = GetAttributeValue(id);
                return actual && mux::runtime::same_item(actual, value) ? Clone() : nullptr;
            }

            void GetBoundingRectangles(com_array<double>& output)
            {
                auto control = editor();
                auto view = get_self<Editor>(control);
                auto transform = control.TransformToVisual(nullptr);
                Screen screen(view);
                std::vector<double> result;
                auto topLeft = transform.TransformPoint({});
                auto bottomRight = transform.TransformPoint({ float(control.ActualWidth()), float(control.ActualHeight()) });
                for (auto i = first; i < last; ++i)
                {
                    auto start = view->character(i, false);
                    auto end = view->character(i, true);
                    auto a = transform.TransformPoint({ std::min(start.X, end.X), start.Y });
                    auto b = transform.TransformPoint({ std::max(start.X, end.X), start.Y + start.Height });
                    a.X = std::max(a.X, topLeft.X);
                    a.Y = std::max(a.Y, topLeft.Y);
                    b.X = std::min(b.X, bottomRight.X);
                    b.Y = std::min(b.Y, bottomRight.Y);
                    if (b.X <= a.X || b.Y <= a.Y) continue;
                    auto x = screen.origin.x + a.X * screen.scale, y = screen.origin.y + a.Y * screen.scale;
                    auto w = (b.X - a.X) * screen.scale, h = (b.Y - a.Y) * screen.scale;
                    if (!result.empty())
                    {
                        auto prev = result.data() + result.size() - 4;
                        if (prev[1] == y && prev[3] == h && x <= prev[0] + prev[2] + .5 && x + w >= prev[0] - .5)
                        {
                            auto right = std::max(x + w, prev[0] + prev[2]);
                            prev[0] = std::min(x, prev[0]);
                            prev[2] = right - prev[0];
                            continue;
                        }
                    }
                    result.insert(result.end(), { x, y, w, h });
                }
                output = com_array<double>(result.begin(), result.end());
            }

            void Select() { auto control = editor(); control.Select(first, last - first); }
            // TextBox is a single-selection provider. Multi-range changes are invalid.
            void AddToSelection() { throw hresult_error(HRESULT(UIA_E_INVALIDOPERATION)); }
            void RemoveFromSelection() { throw hresult_error(HRESULT(UIA_E_INVALIDOPERATION)); }
            void ScrollIntoView(bool top)
            {
                auto control = editor();
                auto view = get_self<Editor>(control);
                view->scroll_range(top ? first : last, top);
            }
            void ShowContextMenu()
            {
                auto control = editor();
                auto view = get_self<Editor>(control);
                auto rect = view->character(first, false);
                view->context_menu({ rect.X, rect.Y + rect.Height });
            }

            weak_ref<Controls::TextBox> owner;
            Raw enclosing;
            int32_t first, last;
        };
    }

    Controls::TextBox TextBoxAutomationPeer::editor()
    {
        auto control = Owner().try_as<Controls::TextBox>();
        if (!control) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
        return control;
    }

    AutomationPeer::Object TextBoxAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::Value) return get_strong().as<Automation::Provider::IValueProvider>();
        if (kind == Pattern::Text) return get_strong().as<Automation::Provider::ITextProvider>();
        if (kind == Pattern::Text2) return get_strong().as<Automation::Provider::ITextProvider2>();
        if (kind == Pattern::TextEdit) return get_strong().as<Automation::Provider::ITextEditProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(kind);
    }

    hstring TextBoxAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (name.empty() && Owner()) name = mux::runtime::item_text(editor().Header());
        return name;
    }

    hstring TextBoxAutomationPeer::GetHelpTextCore()
    {
        auto help = FrameworkElementAutomationPeer::GetHelpTextCore();
        if (help.empty() && Owner())
        {
            auto control = editor();
            help = mux::runtime::item_text(control.Description());
            if (help.empty()) help = control.PlaceholderText();
        }
        return help;
    }

    hstring TextBoxAutomationPeer::GetAccessKeyCore()
    {
        auto key = FrameworkElementAutomationPeer::GetAccessKeyCore();
        if (!Owner() || !key.empty() || resolvingAccessKey) return key;
        auto control = editor();
        if (!control.AccessKey().empty()) return control.AccessKey();
        auto parent = get_self<Editor>(control)->templatedParent.get().try_as<Controls::AutoSuggestBox>();
        if (!parent) return key;
        resolvingAccessKey = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ resolvingAccessKey };
        if (auto peer = CreatePeerForElement(parent)) key = peer.GetAccessKey();
        return key;
    }

    collections::IIterable<AutomationPeer::Peer> TextBoxAutomationPeer::GetDescribedByCore()
    {
        auto base = FrameworkElementAutomationPeer::GetDescribedByCore();
        if (!Owner()) return base;
        auto control = editor();
        if (!control.Text().empty() || control.PlaceholderText().empty()) return base;
        auto hint = get_self<Editor>(control)->GetTemplateChild(L"PlaceholderTextContentPresenter").try_as<Xaml::UIElement>();
        if (!hint) return base;
        auto peer = CreatePeerForElement(hint);
        if (!peer) return base;
        auto items = single_threaded_vector<Peer>();
        if (base) for (auto const& item : base) if (item != peer) items.Append(item);
        items.Append(peer);
        return items;
    }

    bool TextBoxAutomationPeer::IsReadOnly() { return editor().IsReadOnly() || !IsEnabled(); }
    hstring TextBoxAutomationPeer::Value() { return editor().Text(); }

    void TextBoxAutomationPeer::SetValue(hstring const& value)
    {
        auto control = editor();
        if (!control.IsEnabled()) throw hresult_error(UIA_E_ELEMENTNOTENABLED);
        if (control.IsReadOnly()) throw hresult_error(HRESULT(UIA_E_INVALIDOPERATION));
        control.Text(value);
    }

    TextBoxAutomationPeer::Range TextBoxAutomationPeer::range(int32_t first, int32_t last)
    {
        auto control = editor();
        auto source = get_self<Editor>(control)->richInput ? EventsSource() : nullptr;
        return make<TextBoxRange>(control, ProviderFromPeer(source ? source : get_strong().as<Peer>()), first, last);
    }

    TextBoxAutomationPeer::Range TextBoxAutomationPeer::DocumentRange()
    {
        return range(0, int32_t(editor().Text().size()));
    }

    com_array<TextBoxAutomationPeer::Range> TextBoxAutomationPeer::GetSelection()
    {
        auto control = editor();
        auto start = control.SelectionStart();
        return { range(start, start + control.SelectionLength()) };
    }

    com_array<TextBoxAutomationPeer::Range> TextBoxAutomationPeer::GetVisibleRanges()
    {
        auto control = editor();
        auto view = get_self<Editor>(control);
        auto size = control.RenderSize();
        if (size.Width <= 0 || size.Height <= 0 || IsOffscreen()) return {};
        auto a = view->hit({ 0, 0 }), b = view->hit({ size.Width, size.Height });
        return { range(std::min(a, b), std::max(a, b)) };
    }

    TextBoxAutomationPeer::Range TextBoxAutomationPeer::RangeFromPoint(Point const& point)
    {
        auto control = editor();
        auto view = get_self<Editor>(control);
        Screen screen(view);
        Point root{ float((double(point.X) - screen.origin.x) / screen.scale), float((double(point.Y) - screen.origin.y) / screen.scale) };
        auto transform = control.TransformToVisual(nullptr).Inverse();
        if (!transform) throw hresult_invalid_argument();
        int32_t position = view->hit(transform.TransformPoint(root));
        return range(position, position);
    }

    TextBoxAutomationPeer::Range TextBoxAutomationPeer::RangeFromChild(Provider const&)
    {
        // A plain TextBox document cannot contain an embedded automation element.
        throw hresult_invalid_argument();
    }

    TextBoxAutomationPeer::Range TextBoxAutomationPeer::RangeFromAnnotation(Provider const&)
    {
        // The editor has no embedded annotation objects.
        throw hresult_invalid_argument();
    }

    TextBoxAutomationPeer::Range TextBoxAutomationPeer::GetCaretRange(bool& active)
    {
        active = HasKeyboardFocus();
        auto control = editor();
        auto caret = get_self<Editor>(control)->insertion_point();
        return range(caret, caret);
    }

    TextBoxAutomationPeer::Range TextBoxAutomationPeer::composition(bool target)
    {
        auto control = editor();
        auto selection = get_self<Editor>(control)->composition_range(target);
        if (!selection) return nullptr;
        return range(selection->first, selection->first + selection->second);
    }

    TextBoxAutomationPeer::Range TextBoxAutomationPeer::GetActiveComposition() { return composition(false); }
    TextBoxAutomationPeer::Range TextBoxAutomationPeer::GetConversionTarget() { return composition(true); }
}

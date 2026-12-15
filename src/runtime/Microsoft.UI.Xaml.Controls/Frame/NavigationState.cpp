// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "NavigationState.h"
#include "runtime/Microsoft.UI.Xaml/Application/Application.mux.h"
#include "runtime/Microsoft.UI.Xaml.Navigation/PageStackEntry/PageStackEntry.mux.h"
#include "runtime/Microsoft.UI.Xaml.XamlTypeInfo/Metadata/Metadata.h"
#include <charconv>

namespace mux::runtime::navigation
{
    using namespace winrt;
    using Kind = Windows::UI::Xaml::Interop::TypeKind;
    using Value = Windows::Foundation::IPropertyValue;
    using Tag = Windows::Foundation::PropertyType;
    using Transition = xaml::Media::Animation::NavigationTransitionInfo;
    using TransitionOverrides = xaml::Media::Animation::INavigationTransitionInfoOverrides;

    static markup::Type resolve_type(TypeName const& type)
    {
        if (type.Name.empty()) throw hresult_invalid_argument();
        if (auto builtIn = markup::resolve(type.Name)) return builtIn;
        auto app = xaml::implementation::Application::Current();
        if (auto provider = app.try_as<xaml::Markup::IXamlMetadataProvider>())
        {
            if (auto result = provider.GetXamlType(type.Name)) return result;
            return provider.GetXamlType(type);
        }
        return nullptr;
    }

    TypeName page_type(TypeName const& type)
    {
        // The history format stores the full name only. Ask the application's
        // metadata provider for its native TypeKind when restoring local pages.
        if (auto info = resolve_type(type))
        {
            auto result = info.UnderlyingType();
            if (!result.Name.empty()) return result;
        }
        return type;
    }

    Object activate(TypeName const& type)
    {
        if (auto info = resolve_type(type))
        {
            info.RunInitializer();
            return info.ActivateInstance();
        }
        return get_activation_factory(type.Name).ActivateInstance<Object>();
    }

    // Version 1 uses the Windows.Foundation.PropertyType numbers and the same
    // scalar formatting as ValueConversionHelpers in the original frame.
    static hstring parameter_text(Value const& value, Tag tag)
    {
        wchar_t buffer[50]{};
        switch (tag)
        {
        case Tag::UInt8: return to_hstring(uint32_t(value.GetUInt8()));
        case Tag::Int16: return to_hstring(value.GetInt16());
        case Tag::UInt16: return to_hstring(value.GetUInt16());
        case Tag::Int32: return to_hstring(value.GetInt32());
        case Tag::UInt32: return to_hstring(value.GetUInt32());
        case Tag::Int64: return to_hstring(value.GetInt64());
        case Tag::UInt64: return to_hstring(value.GetUInt64());
        case Tag::Single:
        case Tag::Double:
            if (swprintf_s(buffer, L"%g", tag == Tag::Single ? double(value.GetSingle()) : value.GetDouble()) <= 0)
                throw hresult_error(E_FAIL);
            return hstring(buffer);
        case Tag::Char16:
            buffer[0] = value.GetChar16();
            return hstring(buffer, 1);
        case Tag::Boolean: return value.GetBoolean() ? L"1" : L"0";
        case Tag::String: return value.GetString();
        case Tag::Guid:
            if (!StringFromGUID2(value.GetGuid(), buffer, static_cast<int>(std::size(buffer)))) throw hresult_error(E_FAIL);
            return hstring(buffer);
        default:
            throw hresult_error(E_FAIL, L"The navigation parameter type cannot be serialized.");
        }
    }

    template<class T>
    static T integer(std::wstring_view text)
    {
        // Bound the conversion before narrowing, including UInt8 and the
        // signed minimum values. Lengths and counts are always unsigned.
        char digits[21];
        if (text.empty() || text.size() > std::size(digits)) throw hresult_invalid_argument();
        for (size_t i = 0; i < text.size(); ++i)
        {
            if (text[i] > 127) throw hresult_invalid_argument();
            digits[i] = static_cast<char>(text[i]);
        }
        T result{};
        auto end = digits + text.size();
        auto parsed = std::from_chars(digits, end, result);
        if (parsed.ec != std::errc{} || parsed.ptr != end) throw hresult_invalid_argument();
        return result;
    }

    static Object decode_parameter(Tag tag, hstring const& text)
    {
        switch (tag)
        {
        case Tag::UInt8: return box_value(integer<uint8_t>(text));
        case Tag::Int16: return box_value(integer<int16_t>(text));
        case Tag::UInt16: return box_value(integer<uint16_t>(text));
        case Tag::Int32: return box_value(integer<int32_t>(text));
        case Tag::UInt32: return box_value(integer<uint32_t>(text));
        case Tag::Int64: return box_value(integer<int64_t>(text));
        case Tag::UInt64: return box_value(integer<uint64_t>(text));
        case Tag::Single:
        case Tag::Double:
        {
            wchar_t* end{};
            auto number = wcstod(text.c_str(), &end);
            if (text.empty() || end != text.c_str() + text.size()) throw hresult_invalid_argument();
            return tag == Tag::Single ? box_value(static_cast<float>(number)) : box_value(number);
        }
        case Tag::Char16:
            if (text.size() != 1) throw hresult_invalid_argument();
            return box_value(static_cast<char16_t>(text[0]));
        case Tag::Boolean: return box_value(integer<uint32_t>(text) != 0);
        case Tag::String: return box_value(text);
        case Tag::Guid: return box_value(guid{ std::wstring_view(text) });
        default: throw hresult_invalid_argument();
        }
    }

    struct Writer
    {
        std::wstring data{ L"1" };

        void number(size_t value)
        {
            if (value > UINT32_MAX) throw hresult_out_of_bounds();
            data += L',';
            data += std::to_wstring(value);
        }

        void field(hstring const& value)
        {
            number(value.size());
            if (!value.empty())
            {
                data += L',';
                data.append(value.c_str(), value.size());
            }
        }

        void entry(Entry const& item)
        {
            field(item.SourcePageType().Name);
            if (auto parameter = item.Parameter())
            {
                auto value = parameter.try_as<Value>();
                if (!value) throw hresult_error(E_FAIL, L"The navigation parameter type cannot be serialized.");
                auto tag = value.Type();
                number(static_cast<uint32_t>(tag));
                field(parameter_text(value, tag));
            }
            else number(0);

            if (auto info = item.NavigationTransitionInfo())
            {
                field(get_class_name(info));
                field(info.as<TransitionOverrides>().GetNavigationStateCore());
            }
            else number(0);
        }
    };

    hstring History::serialize() const
    {
        Writer writer;
        // A suppressed restore puts the current page on the back stack. Write
        // it in place as current without popping it or notifying the frame.
        size_t count = back.size() + (current ? 1 : 0);
        writer.number(count ? count + forward.size() : 0);
        if (count)
        {
            writer.number(count - 1);
            for (auto const& value : back) writer.entry(value);
            if (current) writer.entry(current);
            for (auto const& value : forward) writer.entry(value);
        }
        return hstring(writer.data);
    }

    struct Reader
    {
        std::wstring_view remaining;

        std::wstring_view take(size_t length)
        {
            if (length > remaining.size()) throw hresult_invalid_argument();
            auto value = remaining.substr(0, length);
            remaining.remove_prefix(length);
            if (!remaining.empty())
            {
                if (remaining.front() != L',') throw hresult_invalid_argument();
                remaining.remove_prefix(1);
            }
            return value;
        }

        uint32_t number()
        {
            auto length = remaining.find(L',');
            return integer<uint32_t>(take(length == remaining.npos ? remaining.size() : length));
        }

        hstring field()
        {
            auto length = number();
            return length ? hstring(take(length)) : hstring{};
        }

        struct Record
        {
            hstring name;
            Object parameter{ nullptr };
            hstring transitionType;
            hstring transitionState;

            Entry create() const
            {
                Transition info{ nullptr };
                if (!transitionType.empty())
                {
                    info = activate({ transitionType, Kind::Metadata }).as<Transition>();
                    if (!transitionState.empty())
                        info.as<TransitionOverrides>().SetNavigationStateCore(transitionState);
                }
                return Entry(page_type({ name, Kind::Metadata }), parameter, info);
            }
        };

        std::vector<Record> records(uint32_t count, bool withTransitions)
        {
            std::vector<Record> result;
            for (uint32_t i = 0; i < count; ++i)
            {
                auto& item = result.emplace_back();
                item.name = field();
                if (item.name.empty()) throw hresult_invalid_argument();
                auto tag = static_cast<Tag>(number());
                if (tag != Tag::Empty) item.parameter = decode_parameter(tag, field());
                if (withTransitions && !remaining.empty())
                {
                    item.transitionType = field();
                    if (!item.transitionType.empty()) item.transitionState = field();
                }
            }
            if (!remaining.empty()) throw hresult_invalid_argument();
            return result;
        }
    };

    History History::deserialize(hstring const& state, bool suppressNavigate)
    {
        Reader reader{ state };
        if (reader.number() != 1) throw hresult_invalid_argument();
        auto count = reader.number();
        auto index = count ? reader.number() : 0;
        if (count && index >= count) throw hresult_invalid_argument();

        // Pre-Blue callers also supplied version 1 strings without the
        // transition fields. Parse before activating any application types.
        std::vector<Reader::Record> records;
        try { records = Reader(reader).records(count, true); }
        catch (hresult_invalid_argument const&) { records = reader.records(count, false); }

        History history;
        for (uint32_t i = 0; i < count; ++i)
        {
            auto item = records[i].create();
            if (i < index || (i == index && suppressNavigate)) history.back.push_back(item);
            else if (i == index) history.current = item;
            else history.forward.push_back(item);
        }
        return history;
    }
}

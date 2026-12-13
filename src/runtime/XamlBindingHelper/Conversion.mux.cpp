// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "XamlBindingHelper.mux.h"
#include "runtime/Application/Application.mux.h"
#include "runtime/XamlTypeInfo/Metadata.h"
#include "WinUI.projections.g.h"
#include <charconv>

namespace mux::runtime::markup
{
    using namespace winrt;
    namespace
    {
        namespace wf = winrt::Windows::Foundation;
        using Tag = wf::PropertyType;
        using Color = winrt::Windows::UI::Color;
        using Text = std::wstring_view;

        Text trim(Text text)
        {
            constexpr Text spaces = L" \r\n\t";
            auto first = text.find_first_not_of(spaces);
            if (first == Text::npos) return {};
            return text.substr(first, text.find_last_not_of(spaces) - first + 1);
        }

        bool equals(Text a, Text b)
        {
            return a.size() == b.size() && CompareStringOrdinal(a.data(), int(a.size()), b.data(), int(b.size()), TRUE) == CSTR_EQUAL;
        }

        template<typename T> T parse(Text text)
        {
            text = trim(text);
            if (text.starts_with(L'+')) text.remove_prefix(1);
            auto digits = to_string(text);
            T result{};
            auto end = digits.data() + digits.size();
            auto [last, error] = std::from_chars(digits.data(), end, result);
            if (error != std::errc{} || last != end) throw hresult_invalid_argument();
            return result;
        }

        // Preserve integer precision for UInt64 and Int64. Only floating point
        // sources need truncation before conversion to an integral target.
        template<typename T, typename U> T number(U source)
        {
            if constexpr (std::is_floating_point_v<U> && std::is_integral_v<T>)
            {
                auto truncated = std::trunc(double(source));
                double limit = std::ldexp(1., std::numeric_limits<T>::digits);
                if (!(truncated >= (std::is_signed_v<T> ? -limit : 0.) && truncated < limit))
                    throw hresult_invalid_argument();
                return static_cast<T>(truncated);
            }
            else return static_cast<T>(source);
        }

        template<typename T> Object numeric(Text target, T value)
        {
            if (target == L"Double") return box_value(number<double>(value));
            if (target == L"Single") return box_value(number<float>(value));
            if (target == L"Char16") return box_value(number<char16_t>(value));
            if (target == L"Byte" || target == L"UInt8") return box_value(number<uint8_t>(value));
            if (target == L"Int16") return box_value(number<int16_t>(value));
            if (target == L"UInt16") return box_value(number<uint16_t>(value));
            if (target == L"Int32") return box_value(number<int32_t>(value));
            if (target == L"UInt32") return box_value(number<uint32_t>(value));
            if (target == L"Int64") return box_value(number<int64_t>(value));
            if (target == L"UInt64") return box_value(number<uint64_t>(value));
            if (target == L"String")
            {
                if constexpr (std::is_floating_point_v<T>)
                {
                    wchar_t buffer[50]{};
                    if (swprintf_s(buffer, L"%g", double(value)) <= 0) throw hresult_invalid_argument();
                    return box_value(hstring(buffer));
                }
                else if constexpr (std::is_same_v<T, char16_t>)
                {
                    wchar_t ch = wchar_t(value);
                    return box_value(hstring(&ch, 1));
                }
                else return box_value(to_hstring(value));
            }
            if (target == name_of<xaml::GridLength>())
            {
                double pixels = double(value);
                if (!std::isfinite(pixels) || pixels < 0) throw hresult_invalid_argument();
                return box_value(xaml::GridLength{ pixels, xaml::GridUnitType::Pixel });
            }
            return nullptr;
        }

        // XAML lists allow both comma and whitespace separators.
        std::vector<double> components(Text text)
        {
            std::vector<double> parts;
            text = trim(text);
            while (!text.empty())
            {
                auto split = text.find_first_of(L", \r\n\t");
                auto part = parse<double>(text.substr(0, split));
                if (!std::isfinite(part) || parts.size() >= 16) throw hresult_invalid_argument();
                parts.push_back(part);
                if (split == Text::npos) break;
                text = trim(text.substr(split));
                if (text.starts_with(L','))
                {
                    text = trim(text.substr(1));
                    if (text.empty()) throw hresult_invalid_argument();
                }
            }
            return parts;
        }

        Color color(Text text)
        {
            text = trim(text);
            uint32_t argb{};
            if (text.starts_with(L'#'))
            {
                text.remove_prefix(1);
                auto count = text.size();
                if (count != 3 && count != 4 && count != 6 && count != 8) throw hresult_invalid_argument();
                for (auto c : text)
                {
                    uint32_t digit{};
                    if (c >= L'0' && c <= L'9') digit = c - L'0';
                    else if (c >= L'a' && c <= L'f') digit = c - L'a' + 10;
                    else if (c >= L'A' && c <= L'F') digit = c - L'A' + 10;
                    else throw hresult_invalid_argument();
                    argb = count <= 4 ? (argb << 8) | digit * 17 : (argb << 4) | digit;
                }
                if (count == 3 || count == 6) argb |= 0xff000000;
            }
            else if (text.starts_with(L"sc#"))
            {
                auto values = components(text.substr(3));
                if (values.size() != 3 && values.size() != 4) throw hresult_invalid_argument();
                auto offset = values.size() - 3;
                auto channel = [](double f) { return uint8_t(std::round(std::clamp(f, 0., 1.) * 255)); };
                auto srgb = [&](double f) { return channel(f <= .0031308 ? f * 12.92 : 1.055 * std::pow(f, 1. / 2.4) - .055); };
                return { channel(offset ? values[0] : 1.), srgb(values[offset]), srgb(values[offset + 1]), srgb(values[offset + 2]) };
            }
            else
            {
                static constexpr std::pair<Text, uint32_t> named[]{
#include "NamedColors.inl"
                };
                auto it = std::find_if(std::begin(named), std::end(named), [&](auto const& item) { return equals(text, item.first); });
                if (it == std::end(named)) throw hresult_invalid_argument();
                argb = it->second;
            }
            return { uint8_t(argb >> 24), uint8_t(argb >> 16), uint8_t(argb >> 8), uint8_t(argb) };
        }

        wf::TimeSpan time_span(Text text)
        {
            text = trim(text);
            bool negative = text.starts_with(L'-');
            if (negative) text.remove_prefix(1);
            auto first = text.find(L':');
            auto second = first == Text::npos ? Text::npos : text.find(L':', first + 1);
            if (second == Text::npos) throw hresult_invalid_argument();
            auto hours = text.substr(0, first);
            uint64_t days{};
            if (auto dot = hours.find(L'.'); dot != Text::npos)
            {
                days = parse<uint32_t>(hours.substr(0, dot));
                hours.remove_prefix(dot + 1);
            }
            auto minutes = parse<uint32_t>(text.substr(first + 1, second - first - 1));
            auto seconds = parse<double>(text.substr(second + 1));
            if (minutes >= 60 || !(seconds >= 0 && seconds < 60)) throw hresult_invalid_argument();
            auto totalMinutes = (days * 24 + parse<uint32_t>(hours)) * 60 + minutes;
            auto ticks = uint64_t(std::llround(seconds * 10000000));
            if (totalMinutes > (INT64_MAX - ticks) / 600000000) throw hresult_invalid_argument();
            auto total = int64_t(totalMinutes * 600000000 + ticks);
            return wf::TimeSpan(negative ? -total : total);
        }

        Object structure(Text target, Text text)
        {
            text = trim(text);
            if (target == name_of<Color>()) return box_value(color(text));
            if (target == name_of<xaml::Media::Brush>() || target == name_of<xaml::Media::SolidColorBrush>())
                return xaml::Media::SolidColorBrush(color(text));
            if (target == name_of<xaml::Media::FontFamily>()) return xaml::Media::FontFamily(hstring(text));
            if (target == name_of<winrt::Windows::UI::Text::FontWeight>())
            {
                // Use the same weight names and aliases as the XBF reader.
                auto& key = descriptor(xaml::Controls::TextBlock::FontWeightProperty());
                return converted_value(key.xbfProperty, box_value(hstring(text)));
            }
            if (target == name_of<xaml::GridLength>())
            {
                if (equals(text, L"Auto")) return box_value(xaml::GridLength{ 1., xaml::GridUnitType::Auto });
                auto star = text.ends_with(L'*');
                if (star) text = trim(text.substr(0, text.size() - 1));
                double length = star && text.empty() ? 1. : parse<double>(text);
                if (!std::isfinite(length) || length < 0) throw hresult_invalid_argument();
                return box_value(xaml::GridLength{ length, star ? xaml::GridUnitType::Star : xaml::GridUnitType::Pixel });
            }
            if (target == name_of<wf::TimeSpan>() || target == L"TimeSpan") return box_value(time_span(text));
            if (target == name_of<xaml::Media::Animation::KeyTime>())
                return box_value(xaml::Media::Animation::KeyTime{ time_span(text) });
            if (target == name_of<xaml::Duration>())
            {
                if (equals(text, L"Automatic")) return box_value(xaml::Duration{ {}, xaml::DurationType::Automatic });
                if (equals(text, L"Forever")) return box_value(xaml::Duration{ {}, xaml::DurationType::Forever });
                return box_value(xaml::Duration{ time_span(text), xaml::DurationType::TimeSpan });
            }
            if (target == name_of<xaml::Media::Animation::RepeatBehavior>())
            {
                using namespace xaml::Media::Animation;
                if (equals(text, L"Forever")) return box_value(RepeatBehavior{ 0., {}, RepeatBehaviorType::Forever });
                if (text.ends_with(L'x') || text.ends_with(L'X'))
                {
                    auto count = parse<double>(text.substr(0, text.size() - 1));
                    if (!std::isfinite(count) || count < 0) throw hresult_invalid_argument();
                    return box_value(RepeatBehavior{ count, {}, RepeatBehaviorType::Count });
                }
                return box_value(RepeatBehavior{ 0., time_span(text), RepeatBehaviorType::Duration });
            }
            if (target == name_of<xaml::CornerRadius>() || target == name_of<xaml::Thickness>())
            {
                auto values = components(text);
                if (values.size() == 1) values.resize(4, values.front());
                if (target == name_of<xaml::Thickness>())
                {
                    if (values.size() == 2) return box_value(xaml::Thickness{ values[0], values[1], values[0], values[1] });
                    if (values.size() == 4) return box_value(xaml::Thickness{ values[0], values[1], values[2], values[3] });
                }
                else if (values.size() == 4) return box_value(xaml::CornerRadius{ values[0], values[1], values[2], values[3] });
                throw hresult_invalid_argument();
            }
            if (target == name_of<wf::Point>() || target == name_of<wf::Size>() || target == name_of<wf::Rect>() ||
                target == name_of<xaml::Media::Matrix>() || target == name_of<xaml::Media::Media3D::Matrix3D>())
            {
                auto v = components(text);
                if (target == name_of<wf::Point>() && v.size() == 2) return box_value(wf::Point{ float(v[0]), float(v[1]) });
                if (target == name_of<wf::Size>() && v.size() == 2) return box_value(wf::Size{ float(v[0]), float(v[1]) });
                if (target == name_of<wf::Rect>() && v.size() == 4)
                    return box_value(wf::Rect{ float(v[0]), float(v[1]), float(v[2]), float(v[3]) });
                if (target == name_of<xaml::Media::Matrix>() && v.size() == 6)
                    return box_value(xaml::Media::Matrix{ v[0], v[1], v[2], v[3], v[4], v[5] });
                if (target == name_of<xaml::Media::Media3D::Matrix3D>() && v.size() == 16)
                    return box_value(xaml::Media::Media3D::Matrix3D{ v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7],
                        v[8], v[9], v[10], v[11], v[12], v[13], v[14], v[15] });
                throw hresult_invalid_argument();
            }
            return nullptr;
        }

        // Numeric enum literals must have the same projected enum type as
        // values read from XBF. Reuse both generated tables, including gaps.
        Object enum_number(Text target, uint32_t value)
        {
            static auto const ids = []
            {
                std::map<Text, uint16_t> result;
                auto name = [](uint16_t id) -> Text
                {
                    switch (id)
                    {
#include "WinUI.names.g.inl"
                    default: return {};
                    }
                };
                for (uint16_t id = 1; id < 0x8000; ++id)
                    if (auto type = name(id); !type.empty()) result.emplace(type, id);
                return result;
            }();
            auto it = ids.find(target);
            if (it == ids.end()) return nullptr;
            switch (it->second)
            {
#include "WinUI.enums.g.inl"
            default: return nullptr;
            }
        }

        Object literal(Text target, hstring const& text)
        {
            if (target == L"String") return box_value(text);
            if (target == L"Char16")
            {
                if (text.empty()) throw hresult_invalid_argument();
                return box_value(char16_t(text[0]));
            }
            if (target == L"Byte" || target == L"UInt8") return box_value(parse<uint8_t>(text));
            if (target == L"Int16") return box_value(parse<int16_t>(text));
            if (target == L"UInt16") return box_value(parse<uint16_t>(text));
            if (target == L"Int32") return box_value(parse<int32_t>(text));
            if (target == L"UInt32") return box_value(parse<uint32_t>(text));
            if (target == L"Int64") return box_value(parse<int64_t>(text));
            if (target == L"UInt64") return box_value(parse<uint64_t>(text));
            if (target == L"Double") return box_value(parse<double>(text));
            if (target == L"Single") return box_value(parse<float>(text));
            if (target == L"Guid" || target == L"Windows.Foundation.Guid") return box_value(guid{ trim(text) });
            if (target == L"Boolean")
            {
                auto value = trim(text);
                if (equals(value, L"True") || value == L"1") return box_value(true);
                if (equals(value, L"False") || value == L"0") return box_value(false);
                throw hresult_invalid_argument();
            }
            if (auto result = structure(target, text)) return result;
            if (auto result = from_literal(target, text)) return result;
            if (auto type = resolve(target))
            {
                auto value = trim(text);
                if (!value.empty() && value.find_first_not_of(L"0123456789-+") == Text::npos)
                {
                    auto n = value.front() == L'-' ? uint32_t(parse<int32_t>(value)) : parse<uint32_t>(value);
                    if (auto result = enum_number(target, n)) return result;
                }
                return type.CreateFromString(text);
            }
            if (auto app = xaml::implementation::Application::Current().try_as<xaml::Markup::IXamlMetadataProvider>())
                if (auto type = app.GetXamlType(hstring(target))) return type.CreateFromString(text);
            throw hresult_invalid_argument();
        }

        Object convert(Text target, Object const& source)
        {
            if (!source || target.empty()) throw hresult_invalid_argument();
            constexpr Text reference = L"Windows.Foundation.IReference`1<";
            if (target.starts_with(reference) && target.ends_with(L'>'))
                target = target.substr(reference.size(), target.size() - reference.size() - 1);
            constexpr Text foundation = L"Windows.Foundation.";
            if (target.starts_with(foundation))
            {
                auto suffix = target.substr(foundation.size());
                if (suffix == L"String" || suffix == L"Object" || suffix == L"Boolean" || suffix == L"Char16" ||
                    suffix == L"Byte" || suffix == L"UInt8" || suffix == L"Int16" || suffix == L"UInt16" ||
                    suffix == L"Int32" || suffix == L"UInt32" || suffix == L"Int64" || suffix == L"UInt64" ||
                    suffix == L"Double" || suffix == L"Single") target = suffix;
            }
            if (target == L"Object") return source;
            auto name = get_class_name(source);
            Text actual(name);
            if (actual == target || (actual.starts_with(reference) && actual.ends_with(L'>') &&
                actual.substr(reference.size(), actual.size() - reference.size() - 1) == target)) return source;
            if (auto value = source.try_as<wf::IPropertyValue>())
            {
                switch (value.Type())
                {
                case Tag::String: return literal(target, value.GetString());
                case Tag::Boolean:
                    if (target == name_of<xaml::Visibility>())
                        return box_value(value.GetBoolean() ? xaml::Visibility::Visible : xaml::Visibility::Collapsed);
                    if (target == L"Boolean") return source;
                    if (target == L"String") return box_value(hstring(value.GetBoolean() ? L"True" : L"False"));
                    break;
                case Tag::Char16: return numeric(target, value.GetChar16());
                case Tag::UInt8: return numeric(target, value.GetUInt8());
                case Tag::Int16: return numeric(target, value.GetInt16());
                case Tag::UInt16: return numeric(target, value.GetUInt16());
                case Tag::Int32: return numeric(target, value.GetInt32());
                case Tag::UInt32: return numeric(target, value.GetUInt32());
                case Tag::Int64: return numeric(target, value.GetInt64());
                case Tag::UInt64: return numeric(target, value.GetUInt64());
                case Tag::Single: return numeric(target, value.GetSingle());
                case Tag::Double: return numeric(target, value.GetDouble());
                case Tag::Guid:
                    if (target == L"Guid" || target == L"Windows.Foundation.Guid") return source;
                    if (target == L"String")
                    {
                        wchar_t buffer[40]{};
                        if (!StringFromGUID2(value.GetGuid(), buffer, int(std::size(buffer)))) throw hresult_invalid_argument();
                        return box_value(hstring(buffer));
                    }
                    break;
                case Tag::Point: if (target == name_of<wf::Point>()) return source; break;
                case Tag::Rect: if (target == name_of<wf::Rect>()) return source; break;
                case Tag::Size: if (target == name_of<wf::Size>()) return source; break;
                case Tag::TimeSpan: if (target == name_of<wf::TimeSpan>() || target == L"TimeSpan") return source; break;
                case Tag::DateTime: if (target == name_of<wf::DateTime>() || target == L"DateTime") return source; break;
                default: break;
                }
            }
            if (auto uri = source.try_as<wf::Uri>())
            {
                if (target == name_of<wf::Uri>()) return uri;
                if (target == name_of<xaml::Media::ImageSource>() || target == name_of<xaml::Media::Imaging::BitmapImage>())
                    return xaml::Media::Imaging::BitmapImage(uri);
                return literal(target, uri.AbsoluteUri());
            }
            if (target == L"String")
            {
                if (auto provider = source.try_as<xaml::Data::ICustomPropertyProvider>())
                    return box_value(provider.GetStringRepresentation());
                if (auto stringable = source.try_as<wf::IStringable>()) return box_value(stringable.ToString());
                return box_value(name);
            }
            if (target == name_of<xaml::Media::Brush>() || target == name_of<xaml::Media::SolidColorBrush>())
                if (auto argb = source.try_as<Color>()) return xaml::Media::SolidColorBrush(*argb);
            for (auto type = resolve(actual); type; type = type.BaseType())
                if (type.FullName() == target) return source;
            throw hresult_invalid_argument();
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    XamlBindingHelper::Object XamlBindingHelper::ConvertValue(mux::runtime::TypeName const& type, Object const& value)
    {
        try
        {
            if (auto result = mux::runtime::markup::convert(type.Name, value)) return result;
        }
        catch (hresult_error const& error)
        {
            if (error.code() == E_OUTOFMEMORY) throw;
        }
        throw hresult_invalid_argument(L"Cannot convert value to type " + type.Name + L".");
    }
}

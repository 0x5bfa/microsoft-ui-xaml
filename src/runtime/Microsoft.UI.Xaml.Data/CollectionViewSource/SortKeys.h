// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ViewList.h"
#include "runtime/Microsoft.UI.Xaml.Data/BindingExpression/BindingExpression.mux.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation::views
{
    struct SortKey
    {
        enum class Kind : UINT8 { Null, Unordered, String, Number, Boolean, DateTime, TimeSpan };

        Kind kind = Kind::Null;
        bool isInteger = false;
        bool isNegative = false;
        UINT64 magnitude = 0;
        DOUBLE number = 0;
        INT64 ticks = 0;
        std::string sortKey;
    };

    using SortKeys = std::vector<SortKey>;

    // LCMapStringEx rejects an empty string; this is the key of a string of ignorable characters, which
    // CompareStringEx finds equal to it.
    constexpr char c_emptySortKey[] = { 1, 1, 1, 1, 0 };

    // The LCMAP_SORTKEY bytes of a string: memcmp of two keys orders as CompareStringEx with the same locale
    // and flags.
    inline bool TryMakeStringSortKey(_In_opt_z_ LPCWSTR localeName, DWORD flags, _In_reads_(length) LPCWSTR szValue, UINT32 length, _Out_ std::string* pKey)
    {
        if (length == 0)
        {
            pKey->assign(c_emptySortKey, sizeof(c_emptySortKey));
            return true;
        }

        const int size = LCMapStringEx(localeName, LCMAP_SORTKEY | flags, szValue, static_cast<int>(length), nullptr, 0, nullptr, nullptr, 0);
        if (size <= 0)
        {
            return false;
        }

        pKey->resize(static_cast<size_t>(size));
        return LCMapStringEx(localeName, LCMAP_SORTKEY | flags, szValue, static_cast<int>(length), reinterpret_cast<LPWSTR>(pKey->data()), size, nullptr, nullptr, 0) == size;
    }

    inline int SortKeyRank(SortKey::Kind kind)
    {
        switch (kind)
        {
        case SortKey::Kind::Null: return 0;
        case SortKey::Kind::Boolean: return 1;
        case SortKey::Kind::Number: return 2;
        case SortKey::Kind::DateTime: return 3;
        case SortKey::Kind::TimeSpan: return 4;
        case SortKey::Kind::String: return 5;
        default: return 6;
        }
    }

    // An integer (sign and magnitude) against a double that is not NaN, exactly: through a double, integers above 2^53
    // would compare equal to doubles they differ from, and the order would not be total.
    inline int CompareIntegerWithDouble(bool isNegative, UINT64 magnitude, DOUBLE value)
    {
        constexpr DOUBLE c_twoTo64 = 18446744073709551616.0;
        const bool isZero = magnitude == 0;
        if (value >= c_twoTo64)
        {
            return -1;
        }
        if (value <= -c_twoTo64)
        {
            return 1;
        }

        const DOUBLE truncated = std::trunc(value);
        const bool isValueNegative = truncated < 0;
        const UINT64 valueMagnitude = static_cast<UINT64>(isValueNegative ? -truncated : truncated);
        const bool isIntegerNegative = isNegative && !isZero;
        const bool isTruncatedNegative = isValueNegative && valueMagnitude != 0;
        int order = 0;
        if (isIntegerNegative != isTruncatedNegative)
        {
            order = isIntegerNegative ? -1 : 1;
        }
        else if (magnitude != valueMagnitude)
        {
            order = (magnitude < valueMagnitude) ? -1 : 1;
            order = isIntegerNegative ? -order : order;
        }
        if (order != 0)
        {
            return order;
        }

        const DOUBLE fraction = value - truncated;
        return (fraction > 0) ? -1 : ((fraction < 0) ? 1 : 0);
    }

    inline int CompareSortKeys(const SortKey& left, const SortKey& right)
    {
        if (left.kind != right.kind)
        {
            const int leftRank = SortKeyRank(left.kind);
            const int rightRank = SortKeyRank(right.kind);
            return (leftRank > rightRank) - (leftRank < rightRank);
        }

        if (left.kind == SortKey::Kind::Null || left.kind == SortKey::Kind::Unordered)
        {
            return 0;
        }

        switch (left.kind)
        {
        case SortKey::Kind::String:
        {
            const int result = left.sortKey.compare(right.sortKey);
            return (result > 0) - (result < 0);
        }

        case SortKey::Kind::Number:
            if (left.isInteger && right.isInteger)
            {
                if (left.isNegative != right.isNegative)
                {
                    return left.isNegative ? -1 : 1;
                }
                const int magnitudeOrder = (left.magnitude < right.magnitude) ? -1 : ((left.magnitude > right.magnitude) ? 1 : 0);
                return left.isNegative ? -magnitudeOrder : magnitudeOrder;
            }
            if (left.number != left.number || right.number != right.number)
            {
                const bool isLeftNaN = left.number != left.number;
                const bool isRightNaN = right.number != right.number;
                return (isLeftNaN ? 0 : 1) - (isRightNaN ? 0 : 1);
            }
            if (left.isInteger)
            {
                return CompareIntegerWithDouble(left.isNegative, left.magnitude, right.number);
            }
            if (right.isInteger)
            {
                return -CompareIntegerWithDouble(right.isNegative, right.magnitude, left.number);
            }
            return (left.number < right.number) ? -1 : ((left.number > right.number) ? 1 : 0);

        default:
            return (left.ticks < right.ticks) ? -1 : ((left.ticks > right.ticks) ? 1 : 0);
        }
    }


    inline SortKey decode(Value const& value, hstring const& culture)
    {
        SortKey key;
        if (!value) return key;
        using Kind = SortKey::Kind;
        using Type = wf::PropertyType;
        key.kind = Kind::Unordered;
        auto property = value.try_as<wf::IPropertyValue>();
        if (!property) return key;
        switch (property.Type())
        {
        case Type::String:
        {
            auto text = property.GetString();
            if (TryMakeStringSortKey(culture.empty() ? LOCALE_NAME_USER_DEFAULT : culture.c_str(),
                0, text.c_str(), text.size(), &key.sortKey)) key.kind = Kind::String;
            break;
        }
        case Type::Boolean: key.kind = Kind::Boolean; key.ticks = property.GetBoolean(); break;
        case Type::TimeSpan: key.kind = Kind::TimeSpan; key.ticks = property.GetTimeSpan().count(); break;
        case Type::DateTime: key.kind = Kind::DateTime; key.ticks = property.GetDateTime().time_since_epoch().count(); break;
        case Type::Double:
        case Type::Single:
            key.kind = Kind::Number;
            key.number = property.Type() == Type::Single ? property.GetSingle() : property.GetDouble();
            break;
        case Type::UInt8:
        case Type::UInt16:
        case Type::UInt32:
        case Type::UInt64:
            key.kind = Kind::Number;
            key.isInteger = true;
            key.magnitude = property.GetUInt64();
            break;
        case Type::Int16:
        case Type::Int32:
        case Type::Int64:
        {
            auto number = property.GetInt64();
            key.kind = Kind::Number;
            key.isInteger = true;
            key.isNegative = number < 0;
            key.magnitude = key.isNegative ? 0u - uint64_t(number) : uint64_t(number);
            break;
        }
        default: break;
        }
        return key;
    }

    struct SortOrder
    {
        struct Field { hstring path; bool descending; };
        std::vector<Field> fields;
        Data::CollectionViewComparer custom{ nullptr };
        hstring culture;

        SortOrder(List<Data::SortDescription> const& sorts, Data::CollectionViewComparer const& compare,
            hstring const& locale) : custom(compare), culture(locale)
        {
            if (!custom)
                for (auto const& rule : snapshot(sorts))
                    fields.push_back({ rule.PropertyName(), rule.Direction() == Data::CollectionViewSortDirection::Descending });
        }
        SortKeys keys(Value const& item) const
        {
            SortKeys result;
            for (auto const& field : fields)
                result.push_back(decode(BindingExpression::evaluate(item, field.path), culture));
            return result;
        }
        int compare(Value const& a, SortKeys const& left, Value const& b, SortKeys const& right) const
        {
            if (custom) return custom(a, b);
            for (size_t i = 0; i < fields.size(); ++i)
                if (auto order = CompareSortKeys(left.at(i), right.at(i))) return fields[i].descending ? -order : order;
            return 0;
        }
    };

    // Bound the merge by the input size even for a non-transitive app comparer.
    template<class T, class Before>
    void stable_order(std::vector<T>& items, Before before)
    {
        auto count = items.size();
        std::vector<T> merged(count);
        for (size_t width = 1; width < count; width = width <= count / 2 ? width * 2 : count)
        {
            for (size_t start = 0; start < count; )
            {
                auto mid = start + std::min(width, count - start);
                auto end = mid + std::min(width, count - mid);
                auto left = start, right = mid;
                for (auto out = start; out < end; ++out)
                {
                    bool takeRight = left == mid || (right < end && before(items[right], items[left]));
                    merged[out] = items[takeRight ? right++ : left++];
                }
                start = end;
            }
            merged.swap(items);
        }
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "WinUI.types.g.h"

namespace mux::runtime
{
    using namespace winrt;

    // XBF v2 uses byte-aligned little-endian records. Bound each table and
    // node stream independently, including unaligned UTF-16 and float values.
    struct Reader
    {
        std::span<uint8_t const> data;

        auto take(size_t n)
        {
            if (n > data.size()) throw hresult_invalid_argument();
            auto part = data.first(n);
            data = data.subspan(n);
            return part;
        }

        template<class T> T read()
        {
            T value;
            std::memcpy(&value, take(sizeof(T)).data(), sizeof(T));
            return value;
        }

        hstring text()
        {
            auto count = read<uint32_t>();
            auto bytes = take(size_t(count) * sizeof(wchar_t));
            std::wstring value(count, L'\0');
            std::memcpy(value.data(), bytes.data(), bytes.size());
            return hstring(value);
        }

        uint16_t stable()
        {
            auto id = read<uint16_t>();
            if (!(id & 0x8000)) throw hresult_not_implemented(L"XBF local type or member");
            return id & 0x7fff;
        }
    };

    template<class T> Object construct()
    {
        if constexpr (std::is_default_constructible_v<T>) return T{};
        throw hresult_not_implemented(L"XBF constructor");
    }

    static Object activate(uint16_t type)
    {
        switch (type)
        {
#include "WinUI.xbf.g.inl"
        default: throw hresult_not_implemented(L"Unknown XBF type");
        }
    }

    static Identifier member(uint16_t id)
    {
        for (auto key : properties) if (id && key->xbfProperty == id) return property(*key);
        throw hresult_not_implemented(L"Unknown XBF property");
    }

    static Object get_member(Object const& owner, uint16_t id)
    {
        switch (id)
        {
#include "WinUI.collections.g.inl"
        default: return owner.as<xaml::DependencyObject>().GetValue(member(id));
        }
    }

    static void append(Object const& collection, Object const& value)
    {
        using namespace winrt::Windows::Foundation::Collections;
        if (auto list = collection.try_as<IVector<Visual>>()) list.Append(value.as<Visual>());
        else if (auto list = collection.try_as<IVector<Object>>()) list.Append(value);
        else throw hresult_not_implemented(L"XBF collection element type");
    }

    struct Xbf
    {
        std::vector<hstring> strings;

        Object constant(Reader& reader)
        {
            switch (reader.read<uint8_t>())
            {
            case 1: return box_value(false);
            case 2: return box_value(true);
            case 3: return box_value(double(reader.read<float>()));
            case 4: return box_value(reader.read<int32_t>());
            case 5:
            {
                auto index = reader.read<uint16_t>() & 0x7fff;
                if (size_t(index) >= strings.size()) throw hresult_invalid_argument();
                return box_value(strings[index]);
            }
            case 6: return box_value(xaml::Thickness{ reader.read<float>(), reader.read<float>(),
                reader.read<float>(), reader.read<float>() });
            case 9: return box_value(reader.text());
            case 10: return box_value(hstring{});
            default: throw hresult_not_implemented(L"XBF constant");
            }
        }

        void load(Object const& component, Reader file)
        {
            if (file.read<uint32_t>() != 0x00464258) throw hresult_invalid_argument();
            auto metadata = file.read<uint32_t>();
            auto body = file.read<uint32_t>();
            Reader meta{ file.take(metadata) };
            Reader streams{ file.take(body) };
            if (meta.read<uint32_t>() != 2) throw hresult_not_implemented(L"XBF version");
            auto minor = meta.read<uint32_t>();
            auto start = meta.read<uint64_t>();
            auto end = meta.read<uint64_t>();
            if (start < 24 || start > end || end > metadata) throw hresult_invalid_argument();
            meta.take(start - 24);
            Reader table{ meta.take(end - start) };
            for (auto count = table.read<uint32_t>(); count; --count)
            {
                strings.push_back(table.text());
                if (minor >= 1 && table.read<uint16_t>()) throw hresult_invalid_argument();
            }

            auto count = streams.read<uint32_t>();
            if (count != 1) throw hresult_not_implemented(L"Deferred XBF streams");
            auto first = streams.read<uint32_t>();
            auto lines = streams.read<uint32_t>();
            if (lines < first) throw hresult_invalid_argument();
            streams.take(first);
            Reader nodes{ streams.take(lines - first) };
            auto connector = component.try_as<xaml::Markup::IComponentConnector>();
            std::vector<Object> stack;
            Object pending{ nullptr };
            auto current = [&]() -> Object
            {
                if (stack.empty()) throw hresult_invalid_argument();
                return stack.back();
            };
            while (!nodes.data.empty())
            {
                switch (nodes.read<uint8_t>())
                {
                case 3: case 18: // AddNamespace, PushScopeAddNamespace
                    nodes.read<uint16_t>();
                    nodes.text();
                    break;
                case 11: // CheckPeerType
                    if (nodes.text() != get_class_name(component)) throw hresult_invalid_argument();
                    break;
                case 23: // CreateTypeBeginInit on the caller's existing root
                    if (!stack.empty()) throw hresult_invalid_argument();
                    nodes.stable();
                    stack.push_back(component);
                    break;
                case 20: stack.push_back(activate(nodes.stable())); break;
                case 19: // PushScopeGetValue
                {
                    stack.push_back(get_member(current(), nodes.stable()));
                    break;
                }
                case 12:
                {
                    auto id = unbox_value<int32_t>(constant(nodes));
                    if (!connector) throw hresult_no_interface();
                    connector.Connect(id, current());
                    break;
                }
                case 13: current().as<xaml::FrameworkElement>().Name(unbox_value<hstring>(constant(nodes))); break;
                case 26:
                {
                    auto dp = member(nodes.stable());
                    current().as<xaml::DependencyObject>().SetValue(dp, constant(nodes));
                    break;
                }
                case 33: pending = current(); stack.pop_back(); break;
                case 2: current(); stack.pop_back(); break;
                case 8:
                    append(current(), pending);
                    pending = nullptr;
                    break;
                case 7:
                    current().as<xaml::DependencyObject>().SetValue(member(nodes.stable()), pending);
                    pending = nullptr;
                    break;
                default: throw hresult_not_implemented(L"Unsupported XBF node");
                }
            }
            if (!stack.empty() || pending != component) throw hresult_invalid_argument();
        }
    };
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    void Application::LoadComponent(IInspectable const& component, Uri const& uri,
        Controls::Primitives::ComponentResourceLocation)
    {
        if (!component || !uri || uri.SchemeName() != L"ms-appx" || !uri.Host().empty())
            throw hresult_invalid_argument();
        std::wstring path(uri.Path());
        if (path.empty() || path.front() != L'/' || !path.ends_with(L".xaml") ||
            path.find(L"..") != path.npos || path.find_first_of(L"\\:%") != path.npos ||
            path.find(L"//") != path.npos) throw hresult_invalid_argument();
        wchar_t buffer[32768];
        auto length = GetModuleFileNameW(nullptr, buffer, ARRAYSIZE(buffer));
        if (!length || length >= ARRAYSIZE(buffer)) throw_last_error();
        std::wstring file(buffer, length);
        file.resize(file.find_last_of(L'\\'));
        file += path.substr(0, path.size() - 5) + L".xbf";
        std::ifstream stream(file.c_str(), std::ios::binary | std::ios::ate);
        if (!stream) throw hresult_error(HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND));
        auto size = stream.tellg();
        if (size < 0 || size > 64 * 1024 * 1024) throw hresult_invalid_argument();
        std::vector<uint8_t> bytes(static_cast<size_t>(size));
        stream.seekg(0);
        if (!stream.read(reinterpret_cast<char*>(bytes.data()), bytes.size())) throw hresult_invalid_argument();
        mux::runtime::Xbf{}.load(component, { bytes });
    }
}

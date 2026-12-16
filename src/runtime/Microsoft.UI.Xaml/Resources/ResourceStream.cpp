// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "ResourceStream.h"
#include "runtime/Microsoft.UI.Xaml/ResourceManagerRequestedEventArgs/ResourceManagerRequestedEventArgs.h"
#include <appmodel.h>
#include <shcore.h>
#include <shlwapi.h>

#pragma comment(lib, "shlwapi.lib")

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace mux::runtime
{
    using namespace winrt;
    using winrt::Windows::Foundation::Uri;
    namespace mrt = winrt::Microsoft::Windows::ApplicationModel::Resources;
    namespace streams = winrt::Windows::Storage::Streams;
    using Stream = streams::IRandomAccessStream;

    mrt::IResourceManager framework_resource_manager(bool tabular)
    {
        // Keep the manager, and let MRT select qualifiers on each lookup.
        thread_local mrt::ResourceManager controls{ nullptr }, table{ nullptr };
        auto& manager = tabular ? table : controls;
        if (!manager)
        {
            std::wstring path(32768, L'\0');
            auto size = GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase), path.data(), static_cast<DWORD>(path.size()));
            if (!size || size >= path.size()) return nullptr;
            path.resize(size);
            auto separator = path.find_last_of(L'\\');
            if (separator == std::wstring::npos) return nullptr;
            path.resize(separator + 1);
            path += tabular ? L"Microsoft.UI.Xaml.Controls.Tabular.pri" : L"Microsoft.UI.Xaml.Controls.pri";
            if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return nullptr;
            manager = mrt::ResourceManager(hstring(path));
        }
        return manager;
    }

    mrt::ResourceCandidate file_resource(hstring const& name)
    {
        try
        {
            using Request = xaml::implementation::ResourceManagerRequestedEventArgs;
            return Request::request().MainResourceMap().TryGetValue(name);
        }
        catch (hresult_error const& error)
        {
            if (error.code() == E_OUTOFMEMORY) throw;
            return nullptr;
        }
    }

    mrt::ResourceCandidate image_resource(Uri const& uri)
    {
        if (!uri || uri.SchemeName() != L"ms-resource") return nullptr;
        return file_resource(uri.AbsoluteUri());
    }

    static Stream open_file(wchar_t const* path)
    {
        Stream stream{ nullptr };
        check_hresult(CreateRandomAccessStreamOnFile(path, GENERIC_READ, guid_of<Stream>(), put_abi(stream)));
        return stream;
    }

    winrt::Windows::Foundation::IAsyncOperation<Stream> open_image_stream(Uri uri, mrt::ResourceCandidate candidate)
    {
        if (candidate)
        {
            if (candidate.Kind() == mrt::ResourceCandidateKind::FilePath) co_return open_file(candidate.ValueAsString().c_str());
            if (candidate.Kind() == mrt::ResourceCandidateKind::EmbeddedData)
            {
                auto bytes = candidate.ValueAsBytes();
                com_ptr<IStream> input;
                input.attach(SHCreateMemStream(bytes.data(), bytes.size()));
                if (!input) throw std::bad_alloc();
                Stream stream{ nullptr };
                check_hresult(CreateRandomAccessStreamOverStream(input.get(), BSOS_DEFAULT, guid_of<Stream>(), put_abi(stream)));
                co_return stream;
            }
            throw hresult_invalid_argument();
        }

        // A loose file can satisfy a local Files resource without a PRI.
        constexpr std::wstring_view files = L"/Files/";
        if (uri.SchemeName() == L"ms-resource" && uri.Host().empty())
        {
            auto path = uri.Path();
            if (std::wstring_view(path).starts_with(files))
                uri = Uri(L"ms-appx:///" + hstring(std::wstring_view(path).substr(files.size())));
        }

        UINT32 length{};
        if (uri.SchemeName() == L"ms-appx" && uri.Host().empty() &&
            GetCurrentPackageFullName(&length, nullptr) == APPMODEL_ERROR_NO_PACKAGE)
        {
            std::wstring path(32768, 0);
            auto count = GetModuleFileNameW(nullptr, path.data(), DWORD(path.size()));
            if (!count || count >= path.size()) throw_last_error();
            DWORD size = count * 3 + 16;
            std::wstring base(size, 0);
            check_hresult(UrlCreateFromPathW(path.c_str(), base.data(), &size, 0));
            std::wstring relative{ uri.Path() };
            relative.erase(0, relative.find_first_not_of(L'/'));
            uri = Uri(base.c_str(), relative);
        }
        if (uri.SchemeName() == L"file")
        {
            DWORD lengthInChars = 32768;
            std::wstring file(lengthInChars, 0);
            check_hresult(PathCreateFromUrlW(uri.AbsoluteUri().c_str(), file.data(), &lengthInChars, 0));
            co_return open_file(file.c_str());
        }
        co_return co_await streams::RandomAccessStreamReference::CreateFromUri(uri).OpenReadAsync();
    }
}

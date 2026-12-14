// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/WinRT/Host.h"

#include <cstdio>

namespace
{
    namespace xaml = winrt::Microsoft::UI::Xaml;
    namespace controls = xaml::Controls;
    namespace interop = winrt::Windows::UI::Xaml::Interop;

    // Exercise the runtime's managed edge path without loading a CLR. One
    // tracker reference holds one COM reference for this native test target.
    struct TrackerTarget final : winrt::implements<TrackerTarget,
        winrt::Windows::Foundation::IStringable, ::IReferenceTrackerTarget>
    {
        winrt::hstring ToString() const { return L"Debug fixture target"; }
        ULONG STDMETHODCALLTYPE AddRefFromReferenceTracker() noexcept override { return AddRef(); }
        ULONG STDMETHODCALLTYPE ReleaseFromReferenceTracker() noexcept override { return Release(); }
        HRESULT STDMETHODCALLTYPE Peg() noexcept override { return S_OK; }
        HRESULT STDMETHODCALLTYPE Unpeg() noexcept override { return S_OK; }
    };

    // Fixed x64 SE01 and SE02 wire records. Keep the backing buffers alive
    // until the debugger continues the first-chance software exception.
    struct SavedError
    {
        ULONG size;
        ULONG signature;
        HRESULT result;
        ULONG threadAndForm;
        void const* addressOrText;
        ULONG wordSize;
        ULONG count;
        void* const* frames;
    };

    struct NestedError
    {
        SavedError error;
        ULONG nestedKind;
        SavedError const* nested;
    };

    static_assert(sizeof(SavedError) == 40 && sizeof(NestedError) == 56);

    __declspec(noinline) void savedErrors()
    {
        constexpr DWORD code = 0xc000027b;
        void* frames[16]{};
        auto count = CaptureStackBackTrace(0, ARRAYSIZE(frames), frames, nullptr);
        auto thread = GetCurrentThreadId() << 2;
        SavedError text{ sizeof(SavedError), 0x53453031, E_INVALIDARG, thread | 2,
            L"WinUI fixture text", 0, 0, nullptr };
        NestedError binary{
            { sizeof(NestedError), 0x53453032, E_FAIL, thread | 1, frames[0], sizeof(void*), count, frames },
            0x574f5453, &text
        };
        void const* records[]{ &binary, &text };
        ULONG_PTR parameters[]{ reinterpret_cast<ULONG_PTR>(records), ARRAYSIZE(records) };
        __try
        {
            RaiseException(code, 0, ARRAYSIZE(parameters), parameters);
        }
        __except (GetExceptionCode() == code ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
        {
            // The fixture handles this event after WinDbg has inspected it.
        }
    }

    void snapshot(bool stowed)
    {
        auto probe = xaml::DependencyProperty::RegisterAttached(L"ProbeId",
            interop::TypeName{ L"Int32", interop::TypeKind::Primitive },
            interop::TypeName{ L"WinUI.Fixture", interop::TypeKind::Metadata },
            xaml::PropertyMetadata(winrt::box_value(int32_t{})));
        controls::Canvas root;
        controls::Border child;
        root.Name(L"FixtureRoot");
        child.Name(L"FixtureChild");
        child.Width(24);
        child.Height(20);
        child.Opacity(0.75);
        child.SetValue(probe, winrt::box_value(int32_t{ 42 }));
        auto target = winrt::make<TrackerTarget>();
        child.Tag(target);
        auto token = child.Loaded([](auto const&, auto const&) {});
        controls::Canvas::SetLeft(child, 8);
        controls::Canvas::SetTop(child, 6);
        root.Children().Append(child);
        mux::runtime::Host host({ 96, 64 });
        host.content(root);
        host.render();

        auto rootOwner = root.as<::ITrackerOwner>();
        auto childOwner = child.as<::ITrackerOwner>();
        auto managed = target.as<::IReferenceTrackerTarget>();
        wchar_t message[320]{};
        swprintf_s(message, L"WinUI fixture attached, TID 0x%lx\n!xamlelement %p\n!xamlelement %p\n!xamlclrobj %p\n",
            GetCurrentThreadId(), static_cast<void*>(rootOwner.get()), static_cast<void*>(childOwner.get()),
            static_cast<void*>(managed.get()));
        OutputDebugStringW(message);
        std::fputws(message, stdout);
        std::fflush(stdout);
        if (IsDebuggerPresent())
        {
            DebugBreak();
            if (stowed) savedErrors();
        }

        // Keep both controls alive across detachment. A fresh graph snapshot
        // should no longer report the child as attached or parented.
        root.Children().Clear();
        host.render();
        OutputDebugStringW(L"WinUI fixture detached. Reuse the child address.\n");
        if (IsDebuggerPresent()) DebugBreak();
        child.Loaded(token);
        child.Tag(nullptr);
        host.close();
    }
}

int wmain(int argc, wchar_t** argv) try
{
    bool stowed = argc == 2 && std::wstring_view(argv[1]) == L"--stowed";
    if (argc != 1 && !stowed)
    {
        std::fputs("Usage: WinUIDbgFixture.exe [--stowed]\n", stderr);
        return 2;
    }
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    snapshot(stowed);
    mux::runtime::shutdown_thread();
    mux::runtime::release_identifiers();
    winrt::uninit_apartment();
    return 0;
}
catch (winrt::hresult_error const& error)
{
    std::fprintf(stderr, "WinUI fixture HRESULT %08X %ls\n", unsigned(error.code()), error.message().c_str());
    return 1;
}

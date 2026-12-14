// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Image/Image.mux.h"
#include <propsys.h>
#include <castinginterop.h>
#include <mfapi.h>
#include <mfmediaengine.h>
#include <wincodec.h>
#include <mutex>
// MF sharing attributes use DEFINE_GUID and are not exported by mfuuid.lib.
#include <initguid.h>
#include <mfsharingengine.h>

#pragma comment(lib, "propsys.lib")
#pragma comment(lib, "mfuuid.lib")

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace casting = winrt::Windows::Media::Casting;

    // Event revokers stay with the UI object. A controller call may briefly
    // keep the media session alive on a worker after the image has gone.
    struct Image::Sharing
    {
        struct Session;
        struct Controller;
        std::shared_ptr<Session> session;
        weak_ref<Media::Imaging::BitmapImage> observed;
        Media::Imaging::BitmapImage::ImageOpened_revoker opened;
    };

    // The image owns the engine. Both the OS and the engine can retain the
    // casting source after the visual is gone, so the controller only keeps
    // a weak reference back to this session.
    struct Image::Sharing::Session
    {
        casting::CastingSource source{ nullptr };
        weak_ref<Image> image;
        UI::Dispatching::DispatcherQueue queue{ nullptr };

        std::once_flag startup;
        std::unique_ptr<std::remove_pointer_t<HMODULE>, decltype(&FreeLibrary)> platform{ nullptr, FreeLibrary };
        decltype(&MFCreateAttributes) createAttributes{};
        decltype(&MFShutdown) shutdown{};

        std::mutex gate;
        com_ptr<IMFImageSharingEngine> engine;
        uint64_t generation{};
        bool connected{};
        Frame sent;

        ~Session()
        {
            disconnect();
            if (shutdown) shutdown();
        }

        void start_platform()
        {
            // Loading WinUI itself must not require the optional media feature.
            platform.reset(LoadLibraryExW(L"mfplat.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32));
            if (!platform) throw_last_error();
            auto start = reinterpret_cast<decltype(&MFStartup)>(GetProcAddress(platform.get(), "MFStartup"));
            auto stop = reinterpret_cast<decltype(&MFShutdown)>(GetProcAddress(platform.get(), "MFShutdown"));
            createAttributes = reinterpret_cast<decltype(&MFCreateAttributes)>(GetProcAddress(platform.get(), "MFCreateAttributes"));
            if (!start || !stop || !createAttributes) throw_hresult(HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));
            check_hresult(start(MF_VERSION, MFSTARTUP_FULL));
            shutdown = stop;
        }

        HRESULT initialize(::IUnknown* renderer, ::IUnknown* callback, casting::ICastingSource const& input)
        {
            uint64_t revision;
            {
                std::scoped_lock lock(gate);
                if (engine) return S_OK;
                revision = generation;
            }
            std::call_once(startup, [this] { start_platform(); });
            com_ptr<IMFAttributes> attributes;
            check_hresult(createAttributes(attributes.put(), 4));
            check_hresult(attributes->SetUnknown(MF_SHARING_ENGINE_CALLBACK, callback));
            check_hresult(attributes->SetUnknown(MF_SHARING_ENGINE_SHAREDRENDERER, renderer));
            check_hresult(attributes->SetUINT32(MF_SHUTDOWN_RENDERER_ON_ENGINE_SHUTDOWN, TRUE));
            if (auto uri = input.PreferredSourceUri())
                check_hresult(attributes->SetString(MF_PREFERRED_SOURCE_URI, uri.AbsoluteUri().c_str()));

            auto factory = create_instance<IMFSharingEngineClassFactory>(CLSID_MFImageSharingEngineClassFactory);
            com_ptr<::IUnknown> instance;
            check_hresult(factory->CreateInstance(0, attributes.get(), instance.put()));
            auto candidate = instance.as<IMFImageSharingEngine>();
            {
                std::scoped_lock lock(gate);
                if (revision == generation && !engine)
                {
                    engine = std::move(candidate);
                    return S_OK;
                }
            }
            candidate->Shutdown();
            return E_ABORT;
        }

        HRESULT connect()
        {
            {
                std::scoped_lock lock(gate);
                if (!engine) return HRESULT_FROM_WIN32(ERROR_INVALID_STATE);
                connected = true;
                sent = {};
            }
            // A connection may originate on a media worker. Resolve the
            // weak visual and read its ImageSource only on its dispatcher.
            if (!queue || !queue.TryEnqueue([weak = image]
                {
                    if (auto owner = weak.get()) owner->share_frame();
                }))
            {
                disconnect();
                return RO_E_CLOSED;
            }
            return S_OK;
        }

        void disconnect() noexcept
        {
            com_ptr<IMFImageSharingEngine> previous;
            {
                std::scoped_lock lock(gate);
                ++generation;
                connected = false;
                sent = {};
                previous = std::move(engine);
            }
            // Shutdown can reenter the controller through IMFMediaEngineNotify.
            if (previous) previous->Shutdown();
        }

        void publish(Frame const& frame)
        {
            com_ptr<IMFImageSharingEngine> target;
            {
                std::scoped_lock lock(gate);
                if (!connected || !engine) return;
                if (!frame.pixels)
                {
                    sent = {};
                    return; // ArrangeOverride will supply the decoded image.
                }
                if (sent.pixels == frame.pixels && sent.width == frame.width && sent.height == frame.height) return;
                target = engine;
            }

            if (!frame.width || !frame.height || frame.width > frame.pixels.Length() / 4 / frame.height)
                throw hresult_invalid_argument();
            auto factory = create_instance<IWICImagingFactory>(CLSID_WICImagingFactory);
            com_ptr<IWICBitmap> bitmap;
            auto stride = frame.width * 4;
            check_hresult(factory->CreateBitmapFromMemory(frame.width, frame.height, GUID_WICPixelFormat32bppPBGRA,
                stride, stride * frame.height, frame.pixels.data(), bitmap.put()));
            check_hresult(target->SetSource(bitmap.get()));
            std::scoped_lock lock(gate);
            if (engine.get() == target.get() && connected) sent = frame;
        }
    };

    struct Image::Sharing::Controller : implements<Controller, casting::ICastingSource,
        ::ICastingSourceInfo, ::ICastingController, ::IMFMediaEngineNotify>
    {
        using Uri = winrt::Windows::Foundation::Uri;
        using Handler = com_ptr<::ICastingEventHandler>;
        explicit Controller(std::shared_ptr<Session> const& session) : owner(session) {}

        std::weak_ptr<Session> owner;
        std::mutex mutex;
        Uri preferred{ nullptr };
        std::vector<Handler> listeners;

        Uri PreferredSourceUri()
        {
            std::scoped_lock lock(mutex);
            return preferred;
        }

        void PreferredSourceUri(Uri const& value)
        {
            std::scoped_lock lock(mutex);
            preferred = value;
        }

        HRESULT __stdcall GetController(::ICastingController** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = static_cast<::ICastingController*>(this);
            (*result)->AddRef();
            return S_OK;
        }

        HRESULT __stdcall GetProperties(INamedPropertyStore** result) noexcept final try
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            com_ptr<INamedPropertyStore> store;
            check_hresult(PSCreateMemoryPropertyStore(__uuidof(INamedPropertyStore), store.put_void()));
            if (auto uri = PreferredSourceUri())
            {
                auto scheme = uri.SchemeName();
                PROPVARIANT text{};
                text.vt = VT_LPWSTR;
                text.pwszVal = const_cast<PWSTR>(scheme.c_str());
                check_hresult(store->SetNamedValue(CastingSourceInfo_Property_PreferredSourceUriScheme, text));
            }
            PROPVARIANT types{};
            types.vt = VT_UI4;
            types.ulVal = static_cast<ULONG>(casting::CastingPlaybackTypes::Picture);
            check_hresult(store->SetNamedValue(CastingSourceInfo_Property_CastingTypes, types));
            PROPVARIANT protection{};
            protection.vt = VT_BOOL;
            protection.boolVal = VARIANT_FALSE;
            check_hresult(store->SetNamedValue(CastingSourceInfo_Property_ProtectedMedia, protection));
            *result = store.detach();
            return S_OK;
        }
        catch (...) { return to_hresult(); }

        HRESULT __stdcall Advise(::ICastingEventHandler* handler, DWORD* cookie) noexcept final try
        {
            if (!cookie) return E_POINTER;
            *cookie = 0;
            if (!handler) return E_POINTER;
            Handler entry;
            entry.copy_from(handler);
            std::scoped_lock lock(mutex);
            auto slot = std::find_if(listeners.begin(), listeners.end(), [](auto const& item) { return !item; });
            auto index = size_t(slot - listeners.begin());
            if (index >= MAXDWORD) return HRESULT_FROM_WIN32(ERROR_ARITHMETIC_OVERFLOW);
            if (slot == listeners.end()) listeners.push_back(std::move(entry));
            else *slot = std::move(entry);
            *cookie = static_cast<DWORD>(index + 1);
            return S_OK;
        }
        catch (...) { return to_hresult(); }

        HRESULT __stdcall UnAdvise(DWORD cookie) noexcept final
        {
            Handler removed;
            {
                std::scoped_lock lock(mutex);
                if (!cookie || cookie > listeners.size()) return E_INVALIDARG;
                removed = std::move(listeners[cookie - 1]);
            }
            return S_OK;
        }

        HRESULT __stdcall Initialize(::IUnknown* castingEngine, ::IUnknown* castingSource) noexcept final try
        {
            if (!castingEngine || !castingSource) return E_POINTER;
            auto session = owner.lock();
            if (!session) return HRESULT_FROM_WIN32(ERROR_INVALID_STATE);
            com_ptr<::IInspectable> renderer;
            check_hresult(castingEngine->QueryInterface(__uuidof(::IInspectable), renderer.put_void()));
            casting::ICastingSource input{ nullptr };
            check_hresult(castingSource->QueryInterface(guid_of<casting::ICastingSource>(), put_abi(input)));
            return session->initialize(renderer.get(), static_cast<::IMFMediaEngineNotify*>(this), input);
        }
        catch (...) { return to_hresult(); }

        HRESULT __stdcall Connect() noexcept final try
        {
            auto session = owner.lock();
            return session ? session->connect() : HRESULT_FROM_WIN32(ERROR_INVALID_STATE);
        }
        catch (...) { return to_hresult(); }

        HRESULT __stdcall Disconnect() noexcept final
        {
            auto session = owner.lock();
            if (!session) return HRESULT_FROM_WIN32(ERROR_INVALID_STATE);
            session->disconnect();
            return S_OK;
        }

        // Take a snapshot so handlers can unsubscribe from inside a callback.
        // A failing listener must not suppress the remaining notifications.
        HRESULT __stdcall EventNotify(DWORD event, DWORD_PTR, DWORD) noexcept final try
        {
            CASTING_CONNECTION_STATE state{};
            bool failed{};
            switch (event)
            {
            case MF_MEDIA_ENGINE_EVENT_PLAYING:
                state = CASTING_CONNECTION_STATE_RENDERING;
                break;
            case MF_SHARING_ENGINE_EVENT_DISCONNECT:
                state = CASTING_CONNECTION_STATE_DISCONNECTED;
                break;
            case MF_SHARING_ENGINE_EVENT_STOPPED:
            case MF_MEDIA_ENGINE_EVENT_PAUSE:
            case MF_MEDIA_ENGINE_EVENT_EMPTIED:
            case MF_MEDIA_ENGINE_EVENT_ENDED:
                state = CASTING_CONNECTION_STATE_CONNECTED;
                break;
            case MF_SHARING_ENGINE_EVENT_ERROR:
            case MF_MEDIA_ENGINE_EVENT_ERROR:
                failed = true;
                break;
            default:
                return S_OK;
            }
            std::vector<Handler> snapshot;
            {
                std::scoped_lock lock(mutex);
                snapshot = listeners;
            }
            for (auto const& handler : snapshot)
            {
                if (!handler) continue;
                if (failed) handler->OnError(CASTING_CONNECTION_ERROR_STATUS_UNKNOWN, nullptr);
                else handler->OnStateChanged(state);
            }
            return S_OK;
        }
        catch (...) { return to_hresult(); }
    };

    casting::CastingSource Image::GetAsCastingSource()
    {
        tracking.check_thread();
        if (!sharing)
        {
            auto session = std::make_shared<Sharing::Session>();
            session->image = get_weak();
            session->queue = DispatcherQueue();
            session->source = make_self<Sharing::Controller>(session).as<casting::CastingSource>();
            sharing = std::make_shared<Sharing>();
            sharing->session = std::move(session);
            share_frame();
        }
        return sharing->session->source;
    }

    void Image::share_frame()
    {
        if (auto state = sharing)
        {
            // An off-tree image may finish decoding without another layout pass.
            auto bitmap = Source().try_as<Media::Imaging::BitmapImage>();
            if (state->observed.get() != bitmap)
            {
                state->opened.revoke();
                state->observed = bitmap;
                if (bitmap)
                {
                    state->opened = bitmap.ImageOpened(auto_revoke, [weak = get_weak()](auto const&, auto const&)
                    {
                        if (auto owner = weak.get()) owner->share_frame();
                    });
                }
            }
            auto session = state->session;
            try { session->publish(frame()); }
            catch (hresult_error const&)
            {
                // A disconnected renderer must not break local image layout.
                get_self<Sharing::Controller>(session->source)->EventNotify(MF_SHARING_ENGINE_EVENT_ERROR, 0, 0);
            }
        }
    }
}

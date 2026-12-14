// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "InteractionAudio.h"
#include <winrt/Windows.Media.Audio.h>
#include <winrt/Windows.Media.Render.h>
#include <winrt/Windows.Media.MediaProperties.h>
#include <MemoryBuffer.h>
#include <windows.media.audio.h>
#include <FrameworkUdk/AudioGraphSettingsExtension.h>
#include <array>
#include <mutex>

namespace winrt::Microsoft::UI::Xaml::implementation::sound
{
    namespace Audio = winrt::Windows::Media::Audio;
    namespace WM = winrt::Windows::Media;

    // The system interaction sounds are mono, signed 16-bit PCM at 48 kHz.
    // Cache the buffers in the graph's apartment and rotate the focus sound.
    static WM::AudioFrame load(size_t index)
    {
        constexpr const wchar_t* names[] = { L"Focus0", L"Invoke", L"Show", L"Hide", L"MovePrevious",
            L"MoveNext", L"GoBack", L"Focus1", L"Focus2", L"Focus3", L"Focus4" };
        wchar_t folder[MAX_PATH];
        auto n = GetWindowsDirectoryW(folder, MAX_PATH);
        if (!n || n >= MAX_PATH) return nullptr;
        auto path = std::wstring(folder, n) + L"\\Media\\" + names[index] + L"_48000Hz.raw";
        winrt::file_handle file{ CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr) };
        if (!file) return nullptr;
        LARGE_INTEGER length{};
        if (!GetFileSizeEx(file.get(), &length) || length.QuadPart <= 0 || length.HighPart || (length.LowPart & 1)) return nullptr;
        WM::AudioFrame frame(length.LowPart);
        auto buffer = frame.LockBuffer(WM::AudioBufferAccessMode::Write);
        auto reference = buffer.CreateReference();
        auto bytes = reference.as<::Windows::Foundation::IMemoryBufferByteAccess>();
        BYTE* data{};
        UINT32 capacity{};
        check_hresult(bytes->GetBuffer(&data, &capacity));
        DWORD count{};
        if (capacity < length.LowPart || !ReadFile(file.get(), data, length.LowPart, &count, nullptr) ||
            count != length.LowPart) return nullptr;
        buffer.Length(count);
        return frame;
    }

    struct Session : std::enable_shared_from_this<Session>
    {
        explicit Session(bool spatial) : spatial(spatial) {}

        struct SpatialSettings
        {
            HMODULE module{};
            ~SpatialSettings() { if (module) FreeLibrary(module); }

            void enable(Audio::AudioGraphSettings const& settings)
            {
                // The UDK extension selects the spatial audio endpoint on
                // supported hosts. The public emitter API also works without it.
                if (!module) module = LoadLibraryExW(L"Microsoft.Internal.FrameworkUdk.dll", nullptr,
                    LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
                if (!module) return;
                using Enable = decltype(&AudioGraphSettingsExtension_SetUseSpatialAudioApi);
                if (auto enableSpatial = reinterpret_cast<Enable>(
                    GetProcAddress(module, "AudioGraphSettingsExtension_SetUseSpatialAudioApi")))
                {
                    auto raw = reinterpret_cast<::ABI::Windows::Media::Audio::IAudioGraphSettings*>(get_abi(settings));
                    check_hresult(enableSpatial(raw, TRUE));
                }
            }
        };
        SpatialSettings spatialSettings;

        // Only the serial worker accesses the graph. UI and audio callbacks
        // replace the pending cue without blocking on device initialization.
        std::mutex gate;
        std::optional<Cue> pending;
        bool busy{}, closed{}, failed{}, idle{};
        uint64_t sequence{};
        bool spatial;
        bool running{};
        unsigned focus{};
        Audio::AudioGraph graph{ nullptr };
        Audio::AudioDeviceOutputNode output{ nullptr };
        std::array<WM::AudioFrame, 11> samples{ nullptr, nullptr, nullptr, nullptr, nullptr,
            nullptr, nullptr, nullptr, nullptr, nullptr, nullptr };
        std::vector<Audio::AudioFrameInputNode> voices;

        void schedule()
        {
            if (busy) return;
            busy = true;
            worker(shared_from_this());
        }

        static fire_and_forget stop_later(std::weak_ptr<Session> weak, uint64_t sequence)
        {
            co_await resume_after(std::chrono::seconds{ 2 });
            if (auto self = weak.lock())
            {
                std::scoped_lock lock(self->gate);
                if (self->closed || self->sequence != sequence) co_return;
                self->idle = true;
                self->schedule();
            }
        }

        void reset() noexcept
        {
            voices.clear();
            output = nullptr;
            if (auto old = std::exchange(graph, nullptr))
            {
                try { old.Close(); }
                catch (hresult_error const&) {}
            }
            running = false;
        }

        void submit(Cue const& cue)
        {
            auto index = size_t(cue.kind);
            if (cue.kind == ElementSoundKind::Focus)
            {
                index = focus ? 6 + focus : 0;
                focus = (focus + 1) % 5;
            }
            auto& frame = samples[index];
            if (!frame) frame = load(index);
            if (!frame) return; // Not all Windows editions install sound resources.

            Audio::AudioFrameInputNode node{ nullptr };
            for (auto const& voice : voices)
                if (!voice.QueuedSampleCount()) { node = voice; break; }
            if (!node && voices.size() >= 13) node = voices.front();
            if (!node)
            {
                auto format = WM::MediaProperties::AudioEncodingProperties::CreatePcm(48000, 1, 16);
                node = spatial ? graph.CreateFrameInputNode(format, Audio::AudioNodeEmitter{}) : graph.CreateFrameInputNode(format);
                node.AddOutgoingConnection(output);
                node.AudioFrameCompleted([weak = weak_from_this()](auto const&, auto const&)
                {
                    if (auto self = weak.lock())
                    {
                        std::scoped_lock lock(self->gate);
                        if (!self->closed) stop_later(weak, self->sequence);
                    }
                });
                voices.push_back(node);
            }
            if (spatial) node.Emitter().Position(cue.position);
            if (!running) { graph.Start(); running = true; }
            node.OutgoingGain(cue.volume);
            node.Reset();
            node.AddFrame(frame);
            node.Start();
        }

        static fire_and_forget worker(std::shared_ptr<Session> self)
        {
            co_await resume_background();
            for (;;)
            {
                bool terminate{}, rebuild{}, stop{};
                std::optional<Cue> cue;
                {
                    std::scoped_lock lock(self->gate);
                    terminate = self->closed;
                    rebuild = std::exchange(self->failed, false);
                    stop = std::exchange(self->idle, false);
                    if (self->graph) cue = std::exchange(self->pending, std::nullopt);
                    if (!terminate && !rebuild && !stop && !cue && !self->pending)
                    {
                        self->busy = false;
                        co_return;
                    }
                }
                if (terminate) { self->reset(); co_return; }
                if (rebuild) self->reset();
                try
                {
                    if (!self->graph)
                    {
                        {
                            std::scoped_lock lock(self->gate);
                            if (!cue && !self->pending) continue;
                        }
                        Audio::AudioGraphSettings settings(WM::Render::AudioRenderCategory::SoundEffects);
                        settings.MaxPlaybackSpeedFactor(1.);
                        if (self->spatial) self->spatialSettings.enable(settings);
                        auto result = co_await Audio::AudioGraph::CreateAsync(settings);
                        if (result.Status() != Audio::AudioGraphCreationStatus::Success) throw hresult_error(E_FAIL);
                        auto graph = result.Graph();
                        auto device = co_await graph.CreateDeviceOutputNodeAsync();
                        if (device.Status() != Audio::AudioDeviceNodeCreationStatus::Success) throw hresult_error(E_FAIL);
                        graph.UnrecoverableErrorOccurred([weak = self->weak_from_this()](auto const&, auto const&)
                        {
                            if (auto owner = weak.lock())
                            {
                                std::scoped_lock lock(owner->gate);
                                if (owner->closed) return;
                                owner->failed = true;
                                owner->schedule();
                            }
                        });
                        self->output = device.DeviceOutputNode();
                        self->graph = graph;
                        // A newer UI request may have superseded this one while
                        // initializing the endpoint. Use the latest pending cue.
                        std::scoped_lock lock(self->gate);
                        if (self->closed) continue;
                        if (self->pending) cue = std::exchange(self->pending, std::nullopt);
                    }
                    if (cue) self->submit(*cue);
                    else if (stop && self->running && std::none_of(self->voices.begin(), self->voices.end(),
                        [](auto const& node) { return node.QueuedSampleCount() != 0; }))
                    {
                        self->graph.Stop();
                        self->running = false;
                    }
                }
                catch (...)
                {
                    // Device removal or a missing output must not fail the UI
                    // interaction. Retry graph creation on the next request.
                    self->reset();
                    std::scoped_lock lock(self->gate);
                    if (!cue) self->pending.reset();
                }
            }
        }
    };

    std::shared_ptr<Session> create(bool spatial)
    {
        return std::make_shared<Session>(spatial);
    }

    void play(std::shared_ptr<Session> const& session, Cue const& cue)
    {
        std::scoped_lock lock(session->gate);
        if (session->closed) return;
        session->pending = cue;
        ++session->sequence;
        session->schedule();
    }

    void close(std::shared_ptr<Session>& session)
    {
        if (auto old = std::exchange(session, nullptr))
        {
            std::scoped_lock lock(old->gate);
            old->closed = true;
            old->pending.reset();
            old->schedule();
        }
    }
}

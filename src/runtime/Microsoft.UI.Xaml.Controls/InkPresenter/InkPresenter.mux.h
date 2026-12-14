// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkPresenter/InkInput.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkCanvas/InkCommitScheduler.mux.h"
#include "Controls.InkPresenter.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Manipulable subset of Windows.UI.Input.Inking.InkPresenter. The OS presenter can only be created
    // and called on the IInkDesktopHost ink thread, so this proxy is the single owner of it: it holds
    // the ink host reference (handed in at construction by the owning InkCanvas), creates the OS
    // presenter on the ink thread, and dispatches every operation there through its own work queue.
    // InkCanvas reaches the OS presenter only by calling this proxy; nothing here reaches back into
    // InkCanvas. Getters return the value cached on the UI thread so they never block.
    struct InkPresenter : InkPresenterT<InkPresenter>
    {
        InkPresenter(
            winrt::com_ptr<IInkDesktopHost> const& inkHost,
            std::shared_ptr<std::atomic<DWORD>> const& inkThreadId,
            winrt::Microsoft::UI::Dispatching::DispatcherQueue const& uiDispatcher);

        winrt::Windows::UI::Core::CoreInputDeviceTypes InputDeviceTypes() const noexcept;
        void InputDeviceTypes(winrt::Windows::UI::Core::CoreInputDeviceTypes const& value);

        bool IsInputEnabled() const noexcept;
        void IsInputEnabled(bool value);

        void UpdateDefaultDrawingAttributes(inking::InkDrawingAttributes const& drawingAttributes);
        inking::InkDrawingAttributes CopyDefaultDrawingAttributes();

        void SetPredefinedConfiguration(inking::InkPresenterPredefinedConfiguration const& configuration);

        muxc::InkHighContrastAdjustment HighContrastAdjustment() const noexcept;
        void HighContrastAdjustment(muxc::InkHighContrastAdjustment const& value);

        muxc::InkStrokeContainer StrokeContainer();
        muxc::InkInputProcessingConfiguration InputProcessingConfiguration();
        muxc::InkInputConfiguration InputConfiguration();
        muxc::InkStrokeInput StrokeInput();
        muxc::InkUnprocessedInput UnprocessedInput();

        muxc::InkSynchronizer ActivateCustomDrying();
        bool IsInking() const noexcept;
        bool IsCustomDrying() const noexcept { return !!m_customDrySynchronizer; }

        winrt::event_token StrokesCollected(winrt::Windows::Foundation::TypedEventHandler<muxc::InkPresenter, muxc::InkStrokesCollectedEventArgs> const& handler);
        void StrokesCollected(winrt::event_token const& token);
        winrt::event_token StrokesErased(winrt::Windows::Foundation::TypedEventHandler<muxc::InkPresenter, muxc::InkStrokesErasedEventArgs> const& handler);
        void StrokesErased(winrt::event_token const& token);

        // Internal (not on the winmd surface). Kicks off creation of the OS presenter on the ink host
        // thread. Called once by the owning InkCanvas right after construction (never from the ctor,
        // which cannot safely take a self weak-ref). Idempotent-by-contract: called exactly once.
        void Start();

        // Internal. Binds the ink root visual on the ink thread: SetRootVisual(rootVisual, scheduler->Device()) and a
        // commit handler that routes DirectInk's commit requests to the scheduler, so the device DirectInk edits, the
        // device whose batch ids it polls and the device the scheduler commits are always the same. The root visual
        // must have been created on that device. Then requests a structural commit so the bound ink becomes visible.
        // The bind is always queued, never waited for. If onBindFailed is set, a failed bind posts its HRESULT to it on
        // the UI thread (the caller falls back to another host device); otherwise a failure is dropped. The ink queue
        // is FIFO, so a bind always lands after an unbind queued before it.
        void BindRootVisual(
            winrt::com_ptr<IDCompositionVisual2> const& rootVisual,
            std::shared_ptr<InkCommitScheduler> const& scheduler,
            std::function<void(HRESULT)> onBindFailed = nullptr);
        // Internal. Queues SetCommitRequestHandler(nullptr) / SetRootVisual(nullptr, nullptr) on the ink thread.
        void UnbindRootVisual();

        // Internal (not on the winmd surface). The ink-thread work queue. QueueInkPresenterWorkItem is
        // fire-and-forget; RunInkPresenterWorkItemSync blocks the caller for a result. Both dispatch to
        // the ink host thread and hand the work item this proxy's OS presenter (null-safe until it has
        // been created). Called by the child proxies (via RunOnInkHostThread) and by InkCanvas (for
        // SetRootVisual / SetSize).
        void QueueInkPresenterWorkItem(std::function<void(inking::InkPresenter const&)> workItem);
        // pumpMessages uses a COM-pumping wait (see the free RunOnInkHostThreadSync); pass false for ordinary getters.
        void RunInkPresenterWorkItemSync(std::function<void(inking::InkPresenter const&)> workItem, bool pumpMessages);

        // Internal (not on the winmd surface). Shows/hides the ruler / protractor stencils on the OS
        // presenter. The stencils are constructed against the OS presenter, which lives on the ink thread,
        // so creation and the member are kept on that thread; InkToolBar (same DLL) drives these via
        // winrt::get_self when its ruler toggle / stencil menu button changes.
        void SetRulerEnabled(bool enabled);
        void SetProtractorEnabled(bool enabled);

        // Internal (not on the winmd surface). Backs CoreWetStrokeUpdateSource.Create: returns this presenter's
        // wet-stroke update source, attaching it to the OS source on the ink thread on first use.
        muxc::CoreWetStrokeUpdateSource GetWetStrokeUpdateSource();

        // Internal (not on the winmd surface). Return the OS ruler / protractor for this presenter, creating
        // it on the ink thread if needed (null if the OS presenter does not exist). The returned objects are
        // agile (MarshalingBehavior(Agile)), so InkToolbar hands them to the app through
        // InkToolbarStencilButton.Ruler / Protractor, like UWP.
        inking::InkPresenterRuler EnsureRuler();
        inking::InkPresenterProtractor EnsureProtractor();

        // Internal (not on the winmd surface). Fire our StrokesCollected/StrokesErased events on the UI
        // thread. Called from the stroke-forwarding lambdas after the (agile) strokes have been
        // snapshotted off the ink thread and marshaled back to the UI thread.
        void RaiseStrokesCollected(winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> const& strokes);
        void RaiseStrokesErased(winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> const& strokes);

    private:
        // Runs on the ink thread (from Start's work item) once the OS presenter has been created. Takes
        // ownership of it, applies initial configuration, and wires its StrokesCollected/StrokesErased
        // events into our own event forwarding (snapshot on the ink thread -> marshal to the UI thread
        // via m_uiDispatcher -> raise our events).
        void InitializeOsPresenter(inking::InkPresenter const& osPresenter);

        // The shared ink host (owns the ink thread), handed in by InkCanvas at construction. Used to
        // queue work items; the OS presenter is created and serviced on that thread.
        winrt::com_ptr<IInkDesktopHost> m_inkHost{ nullptr };

        // The ink host's thread id, shared by every presenter on that host (owned by InkCanvas's ThreadData) and
        // recorded by each work item before it runs. Every ink-thread call into a presenter (work items, OS events)
        // comes after the host's first work item, so RunInkPresenterWorkItemSync can always detect a same-thread call
        // and run inline instead of self-deadlocking, even for a presenter whose own Start has not run yet.
        std::shared_ptr<std::atomic<DWORD>> m_inkThreadId;

        // The OS presenter this proxy fronts. Thread-affine to the ink host thread; only ever touched
        // inside ink-thread work items dispatched through the queue above. NEVER touch it on the UI thread.
        inking::InkPresenter m_osPresenter{ nullptr };

        // The owning InkCanvas's UI-thread dispatcher, captured on the UI thread at construction. Used
        // to marshal StrokesCollected/StrokesErased from the ink thread back to the UI thread.
        winrt::Microsoft::UI::Dispatching::DispatcherQueue m_uiDispatcher{ nullptr };

        // UI-thread cache of the last configured values. Initialized to the same defaults
        // InitializeOsPresenter applies on the ink thread.
        winrt::Windows::UI::Core::CoreInputDeviceTypes m_inputDeviceTypes{ winrt::Windows::UI::Core::CoreInputDeviceTypes::Pen };
        bool m_isInputEnabled{ true };
        inking::InkDrawingAttributes m_defaultDrawingAttributes{ nullptr };

        // UI-thread cache of the high-contrast adjustment, mirroring the OS presenter default
        // (UseSystemColorsWhenNecessary). Marshaled to the ink thread on set.
        muxc::InkHighContrastAdjustment m_highContrastAdjustment{ muxc::InkHighContrastAdjustment::UseSystemColorsWhenNecessary };

        // Lazily created, cached child objects (stable instances, like the OS presenter).
        muxc::InkStrokeContainer m_strokeContainer{ nullptr };
        muxc::InkInputProcessingConfiguration m_inputProcessingConfiguration{ nullptr };
        muxc::InkInputConfiguration m_inputConfiguration{ nullptr };
        muxc::InkStrokeInput m_strokeInput{ nullptr };
        muxc::InkUnprocessedInput m_unprocessedInput{ nullptr };

        // Custom drying: the synchronizer handed back by ActivateCustomDrying (UI-thread cached; repeated
        // calls return the same instance, UWP parity). It fronts the OS InkSynchronizer; this proxy keeps
        // only this projected wrapper, never the raw OS one.
        muxc::InkSynchronizer m_customDrySynchronizer{ nullptr };

        // The wet-stroke update source handed out by CoreWetStrokeUpdateSource.Create (one per presenter, like the
        // OS source it fronts). Create can run on the UI thread or the ink thread, so it is guarded by a lock.
        std::mutex m_wetStrokeUpdateSourceLock;
        muxc::CoreWetStrokeUpdateSource m_wetStrokeUpdateSource{ nullptr };

        // Ruler / protractor stencils bound to the OS presenter. Only assigned inside serialized
        // ink-thread work items; the objects themselves are agile (see EnsureRuler).
        inking::InkPresenterRuler m_inkRuler{ nullptr };
        inking::InkPresenterProtractor m_inkProtractor{ nullptr };

        winrt::event<winrt::Windows::Foundation::TypedEventHandler<muxc::InkPresenter, muxc::InkStrokesCollectedEventArgs>> m_strokesCollectedEvent;
        winrt::event<winrt::Windows::Foundation::TypedEventHandler<muxc::InkPresenter, muxc::InkStrokesErasedEventArgs>> m_strokesErasedEvent;
    };
}

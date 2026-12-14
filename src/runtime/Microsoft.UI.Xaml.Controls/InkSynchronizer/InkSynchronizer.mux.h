// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkPresenter/InkInput.h"
#include "Controls.InkSynchronizer.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Mirror of Windows.UI.Input.Inking.InkSynchronizer, returned by InkPresenter.ActivateCustomDrying.
    // Lets the app render committed ("dry") ink itself: BeginDry hands back the strokes the presenter just
    // committed and suppresses the presenter's own dry rendering; EndDry releases the wet-ink layer once
    // the app has drawn them. UWP returns the OS InkSynchronizer directly; this mirror exists only because
    // that object is thread-affine to the ink thread, so it forwards BeginDry/EndDry through the owning
    // InkPresenter proxy's work queue and holds no dry-transaction state of its own. The InkPresenter keeps
    // this projected mirror, never the raw OS inking::InkSynchronizer.
    struct InkSynchronizer : InkSynchronizerT<InkSynchronizer>
    {
        InkSynchronizer(winrt::weak_ref<muxc::InkPresenter> const& owner) : m_owner(owner) {}

        winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> BeginDry();
        void EndDry();

        // Internal (not on the winmd surface). Injects the OS InkSynchronizer (from the presenter's OS
        // ActivateCustomDrying) into this UI-thread-created proxy. Called on the ink thread, where the OS
        // synchronizer is valid.
        void Initialize(inking::InkSynchronizer const& osSynchronizer) noexcept { m_osSynchronizer = osSynchronizer; }

    private:
        winrt::weak_ref<muxc::InkPresenter> m_owner{ nullptr };

        // The OS InkSynchronizer this mirror fronts (from OS ActivateCustomDrying). Thread-affine to the ink
        // thread; only ever touched inside ink-thread work items. Null until custom drying is activated.
        inking::InkSynchronizer m_osSynchronizer{ nullptr };
    };
}

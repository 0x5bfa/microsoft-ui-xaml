// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.Popup.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct PopupWindow;

    struct Popup : generated::PopupT<Popup>
    {
        using Mode = Primitives::PopupPlacementMode;
        using Link = UI::Content::ContentExternalBackdropLink;
        Popup();
        Object initial(Property const&) override;
        static bool DefaultShouldConstrainToRootBounds() { return true; }
        bool IsConstrainedToRootBounds();
        Mode ActualPlacement() { tracking.check_thread(); return actual; }
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void changing_root(bool) override;
        void prepare() override;
        Size ArrangeOverride(Size const&) override { return {}; }
        Peer OnCreateAutomationPeer() override;

        // The child lives in the popup layer. Including it in children() would
        // also paint it in the declaring panel, subject to that panel's clip.
        void present(Surface&, Size);
        void dismiss();
        bool modal() const { return !!dialog.get(); }
        weak_ref<Controls::ContentDialog> dialog;
        std::function<bool(mux::runtime::Key, mux::runtime::Modifiers)> dialogKey;
        std::function<void()> onDismissed;
        bool drawSmoke{};

    private:
        void synchronize();
        void detach();
        void announce(bool);
        void disconnect_backdrop();
        void place_backdrop(mux::runtime::Container const&, Rect);
        void child_transitions(Visual const&, bool);
        Rect place(Size, Size);
        mux::runtime::Container window_parent(Rect);

        // Keep the open visual alive even if the caller releases its last
        // reference. Host teardown closes every popup before dropping the root.
        Primitives::Popup openPopup{ nullptr };
        weak_ref<Xaml::XamlRoot> registeredRoot;
        weak_ref<Visual> attached;
        weak_ref<Visual> previousFocus;
        Xaml::FocusState previousState{};
        Mode actual{};
        bool openedOnce{}, syncing{}, disconnecting{}, transitionsApplied{}, announced{};
        Link backdropLink{ nullptr };
        weak_ref<Media::SystemBackdrop> connectedBackdrop;
        mux::runtime::Container layer{ nullptr };
        std::shared_ptr<PopupWindow> window;
    };
}

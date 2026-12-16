// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Text.h>
#include <winrt/Microsoft.UI.Xaml.Documents.h>
#include "Controls.RichEditBox.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InputValidationCommand/InputValidationControl.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RichEditBox : validation::InputControl<Controls::RichEditBox,
        generated::RichEditBoxT<RichEditBox, Controls::IInputValidationControl, Controls::IInputValidationControl2>, 473, 0>
    {
        using DocumentType = UI::Text::RichEditTextDocument;
        using Strings = winrt::Windows::Foundation::Collections::IVectorView<hstring>;
        using PointerArgs = Input::PointerRoutedEventArgs;

        static bool DefaultAcceptsReturn() { return true; }
        static bool DefaultIsSpellCheckEnabled() { return true; }
        static bool DefaultIsTextPredictionEnabled() { return true; }
        static bool DefaultIsColorFontEnabled() { return true; }
        static auto DefaultTextAlignment() { return Xaml::TextAlignment::Left; }
        static auto DefaultHorizontalTextAlignment() { return Xaml::TextAlignment::Left; }
        static auto DefaultTextWrapping() { return Xaml::TextWrapping::NoWrap; }
        static auto DefaultTextReadingOrder() { return Xaml::TextReadingOrder::DetectFromContent; }

        DocumentType Document();
        DocumentType TextDocument() { return Document(); }
        winrt::Windows::Foundation::IAsyncOperation<Strings> GetLinguisticAlternativesAsync();
        Primitives::FlyoutBase ProofingMenuFlyout();
        Object initial(Property const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void OnPointerEntered(PointerArgs const&) override;
        void OnPointerExited(PointerArgs const&) override;
        void OnTapped(Input::TappedRoutedEventArgs const&) override;
        void OnPreviewKeyDown(Input::KeyRoutedEventArgs const&) override;
        void update_state(bool) override;
        void changing_root(bool) override;
        Size ArrangeOverride(Size const&) override;
        Peer OnCreateAutomationPeer() override;
        Controls::TextBox editor();
        hstring plain_text();
    private:
        struct DocumentHost;
        std::shared_ptr<DocumentHost> document;
        void configure_document(Property const* property = nullptr);
        void notify_text(bool);
        void notify_selection();
        bool clipboard(uint32_t message);
        void sync_text();
        void sync_selection();
        void sync_properties();
        void format(Controls::TextBlock const&);
        void replace(int32_t, int32_t, std::wstring_view);
        void composing(hstring const&);
        bool select(int32_t, int32_t);
        void attach(Controls::TextBox const&);
        void detach();
        void menu(Controls::ContextMenuEventArgs const&);
        bool navigate_link(int32_t);
        void hint();
        bool syncing{}, selecting{}, changing{}, editing{}, focused{}, pointerOver{}, grouping{};
        int32_t start{}, length{};
        int32_t compositionStart{}, compositionLength{};
        weak_ref<Controls::TextBox> input;
        weak_ref<Controls::ScrollViewer> scroller;
        weak_ref<Controls::StackPanel> stack;
        std::vector<std::unique_ptr<mux::runtime::tracker_ref<Documents::Run>>> runs;
        mux::runtime::tracker_ref<Controls::MenuFlyout> proofing{ tracking };
        Controls::TextBox::TextChanging_revoker textChange;
        Controls::TextBox::TextCompositionStarted_revoker compositionStarted;
        Controls::TextBox::TextCompositionChanged_revoker compositionChanged;
        Controls::TextBox::TextCompositionEnded_revoker compositionEnded;
        Controls::TextBox::CandidateWindowBoundsChanged_revoker candidate;
        Controls::TextBox::ContextMenuOpening_revoker context;
        Controls::TextBox::CopyingToClipboard_revoker copy;
        Controls::TextBox::CuttingToClipboard_revoker cut;
        Controls::TextBox::Paste_revoker paste;
    };
}

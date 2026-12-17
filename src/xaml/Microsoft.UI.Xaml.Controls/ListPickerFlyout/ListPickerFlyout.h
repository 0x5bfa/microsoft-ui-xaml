// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ListPickerFlyout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ListPickerFlyout : generated::ListPickerFlyoutT<ListPickerFlyout>
    {
        using Result = winrt::Windows::Foundation::Collections::IVectorView<Object>;
        using List = winrt::Windows::Foundation::Collections::IVector<Object>;
        ListPickerFlyout();
        List SelectedItems() { return selectionList.get(); }
        static int32_t DefaultSelectedIndex() { return -1; }
        winrt::Windows::Foundation::IAsyncOperation<Result> ShowAtAsync(Xaml::FrameworkElement const& target)
        {
            return show<Result>(target);
        }
        winrt::Windows::Foundation::IAsyncOperation<int32_t> show_index(Controls::ComboBox const& owner);
        bool ShouldShowConfirmationButtons() override
        {
            return SelectionMode() == ListPickerFlyoutSelectionMode::Multiple;
        }
        Controls::Control CreatePresenter() override;
        void OnConfirmed() override;
        void replaced(Property const&, Object const&, Object const&) override;
    private:
        void synchronize(std::vector<Object> const&, bool replace, int32_t preferred = -1);
        struct VisualRow
        {
            weak_ref<Controls::StackPanel> row;
            weak_ref<Controls::ComboBoxItem> container;
            uint32_t index;
        };
        std::vector<VisualRow> visuals;
        weak_ref<Controls::ComboBox> itemsOwner;
        bool indexRequest{};
        void choose(size_t);
        std::vector<weak_ref<Controls::TextBlock>> checks;
        mux::runtime::tracker_ref<List> rows{ tracking }, selectionList{ tracking };
        std::vector<bool> checkedItems;
        void dismissed() override;
        bool updating{};
    };
}

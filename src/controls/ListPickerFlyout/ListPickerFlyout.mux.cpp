// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Resources/Strings.h"
#include "controls/ItemsPickedEventArgs/ItemsPickedEventArgs.mux.h"
#include "controls/ListPickerFlyout/ListPickerFlyout.mux.h"
#include "controls/ListPickerFlyoutPresenter/ListPickerFlyoutPresenter.mux.h"
#include "controls/PickerFlyoutBase/PickerFlyoutBase.mux.h"
#include "runtime/Collections/TrackedVector.h"
#include "controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    ListPickerFlyout::ListPickerFlyout()
    {
        initialize(TitleDescriptor, box_value(localized_string(5032, L"CHOOSE AN ITEM", StringTable::Phone)));
        auto selected = make_self<ObjectVector<Object>>();
        selected->changed = [weak = get_weak()](auto const&, auto const& values)
        {
            if (auto owner = weak.get()) owner->synchronize(values, false);
        };
        selectionList.set(selected.as<List>());
    }

    void ListPickerFlyout::synchronize(std::vector<Object> const& values, bool replace)
    {
        if (updating) return;
        updating = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ updating };
        auto items = item_snapshot(ItemsSource());
        auto first = values.empty() ? Object{ nullptr } : values.front();
        auto it = std::find_if(items.begin(), items.end(), [&](auto const& item) { return same_item(item, first); });
        SelectedIndex(!first || it == items.end() ? -1 : int32_t(it - items.begin()));
        SelectedItem(first);
        SelectedValue(item_value(first, SelectedValuePath()));
        if (replace) SelectedItems().ReplaceAll(values);
    }

    void ListPickerFlyout::replaced(Property const& key, Object const& old, Object const& next)
    {
        PickerFlyoutBase::replaced(key, old, next);
        if (updating) return;
        if (&key == &SelectedValuePathDescriptor || &key == &SelectionModeDescriptor)
        {
            auto values = item_snapshot(SelectedItems());
            if (!ShouldShowConfirmationButtons() && values.size() > 1) values.resize(1);
            synchronize(values, true);
            return;
        }
        if (&key != &SelectedIndexDescriptor && &key != &SelectedItemDescriptor &&
            &key != &SelectedValueDescriptor && &key != &ItemsSourceDescriptor) return;
        auto items = item_snapshot(ItemsSource());
        std::vector<Object> selection;
        if (&key == &SelectedIndexDescriptor)
        {
            auto index = unbox_value<int32_t>(next);
            if (index >= 0 && size_t(index) < items.size()) selection.push_back(items[index]);
        }
        else
        {
            auto value = &key == &ItemsSourceDescriptor ? SelectedItem() : next;
            if (value)
                for (auto const& item : items)
                {
                    auto candidate = &key == &SelectedValueDescriptor ? item_value(item, SelectedValuePath()) : item;
                    if (same_item(value, candidate)) { selection.push_back(item); break; }
                }
        }
        synchronize(selection, true);
    }

    Controls::Control ListPickerFlyout::CreatePresenter()
    {
        auto items = item_snapshot(ItemsSource());
        auto selected = item_snapshot(SelectedItems());
        auto snapshot = make<ObjectVector<Object>>();
        snapshot.ReplaceAll(items);
        rows.set(snapshot);
        checkedItems.clear();
        checks.clear();
        Controls::StackPanel column;
        auto itemTemplate = ItemTemplate();
        for (auto const& item : items)
        {
            auto i = checks.size();
            bool active = std::any_of(selected.begin(), selected.end(), [&](auto const& v) { return same_item(v, item); });
            checkedItems.push_back(active);
            auto button = action({}, [i](auto& owner) { static_cast<ListPickerFlyout&>(owner).choose(i); });
            Controls::StackPanel row;
            row.Orientation(Controls::Orientation::Horizontal);
            Controls::TextBlock mark;
            mark.Text(active ? L"\u2713" : L"");
            mark.Width(24);
            checks.emplace_back(mark);
            row.Children().Append(mark);
            if (itemTemplate)
            {
                auto content = itemTemplate.LoadContent().as<Xaml::FrameworkElement>();
                content.DataContext(item);
                row.Children().Append(content);
            }
            else
            {
                Controls::TextBlock text;
                text.Text(item_text(item_value(item, DisplayMemberPath())));
                row.Children().Append(text);
            }
            button.Content(row);
            column.Children().Append(button);
        }
        Controls::ScrollViewer viewer;
        viewer.MaxHeight(320);
        viewer.Content(column);
        auto view = make_self<ListPickerFlyoutPresenter>();
        view->panel.set(panel_for(viewer, ShouldShowConfirmationButtons()));
        return view.as<Controls::Control>();
    }

    void ListPickerFlyout::choose(size_t i)
    {
        if (i >= checkedItems.size()) return;
        if (ShouldShowConfirmationButtons())
        {
            checkedItems[i] = !checkedItems[i];
            if (auto mark = checks[i].get()) mark.Text(checkedItems[i] ? L"\u2713" : L"");
        }
        else
        {
            std::fill(checkedItems.begin(), checkedItems.end(), false);
            checkedItems[i] = true;
            confirm();
        }
    }

    void ListPickerFlyout::OnConfirmed()
    {
        auto previous = item_snapshot(SelectedItems());
        std::vector<Object> selection;
        auto snapshot = rows.get();
        for (uint32_t i = 0; i < checkedItems.size(); ++i)
            if (checkedItems[i]) selection.push_back(snapshot.GetAt(i));
        using Args = Controls::ItemsPickedEventArgs;
        auto args = make<ItemsPickedEventArgs>();
        for (auto const& item : selection)
        {
            auto it = std::find_if(previous.begin(), previous.end(), [&](auto const& v) { return same_item(item, v); });
            if (it == previous.end()) args.AddedItems().Append(item);
            else previous.erase(it);
        }
        args.RemovedItems().ReplaceAll(previous);
        synchronize(selection, true);
        complete(SelectedItems().GetView());
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ListPickerFlyout, Args>>(
            L"Microsoft.UI.Xaml.Controls.ListPickerFlyout.ItemsPicked", get_strong().as<Controls::ListPickerFlyout>(), args);
        Hide();
    }

    void ListPickerFlyout::dismissed()
    {
        rows.set(nullptr);
        checks.clear();
        checkedItems.clear();
        PickerFlyoutBase::dismissed();
    }
}

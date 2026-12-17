// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/Resources/Strings.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListPickerFlyout/ItemsPickedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListPickerFlyout/ListPickerFlyout.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListPickerFlyout/ListPickerFlyoutPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/PickerFlyoutBase/PickerFlyoutBase.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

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

    winrt::Windows::Foundation::IAsyncOperation<int32_t> ListPickerFlyout::show_index(Controls::ComboBox const& owner)
    {
        itemsOwner = owner;
        indexRequest = true;
        return show<int32_t>(owner);
    }

    void ListPickerFlyout::synchronize(std::vector<Object> const& values, bool replace, int32_t preferred)
    {
        if (updating) return;
        updating = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ updating };
        auto items = item_snapshot(ItemsSource());
        auto first = values.empty() ? Object{ nullptr } : values.front();
        if (values.empty()) preferred = -1;
        else if (preferred < 0 || size_t(preferred) >= items.size() || !same_item(items[preferred], first))
        {
            auto it = std::find_if(items.begin(), items.end(), [&](auto const& item) { return same_item(item, first); });
            preferred = it == items.end() ? -1 : int32_t(it - items.begin());
        }
        SelectedIndex(preferred);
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
            synchronize(values, true, SelectedIndex());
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
        synchronize(selection, true, &key == &SelectedIndexDescriptor ? SelectedIndex() : -1);
    }

    static void copy_container(Controls::ComboBoxItem const& source, Controls::Button const& target)
    {
        using Props = Automation::AutomationProperties;
        if (!source.IsEnabled()) target.IsEnabled(false);
        for (auto const& property : { Props::AcceleratorKeyProperty(), Props::AccessKeyProperty(),
            Props::AutomationIdProperty(), Props::HelpTextProperty(), Props::IsRequiredForFormProperty(),
            Props::ItemStatusProperty(), Props::ItemTypeProperty(), Props::NameProperty(), Props::LabeledByProperty(),
            Props::LiveSettingProperty(), Props::AccessibilityViewProperty() })
        {
            auto value = source.GetValue(property);
            if (value) target.SetValue(property, value);
        }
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
        auto owner = itemsOwner.get();
        auto itemTemplate = ItemTemplate();
        for (auto const& item : items)
        {
            auto i = checks.size();
            bool active = ShouldShowConfirmationButtons() ?
                std::any_of(selected.begin(), selected.end(), [&](auto const& v) { return same_item(v, item); }) :
                int32_t(i) == SelectedIndex();
            checkedItems.push_back(active);
            auto button = action({}, [i](auto& flyout) { static_cast<ListPickerFlyout&>(flyout).choose(i); });
            Controls::ComboBoxItem container{ nullptr };
            if (owner && i < owner.Items().Size())
            {
                container = owner.Items().GetAt(uint32_t(i)).try_as<Controls::ComboBoxItem>();
                if (container) copy_container(container, button);
                else container = owner.ContainerFromIndex(int32_t(i)).try_as<Controls::ComboBoxItem>();
            }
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
            else if (auto visual = item.try_as<Xaml::UIElement>())
            {
                // A ComboBoxItem may already have parented its content. Release it
                // while the picker owns the visual, then return it before completion.
                bool transfer = container && container.Content() == item;
                visuals.push_back({ row, transfer ? container : nullptr, uint32_t(i) });
                if (transfer) container.Content(nullptr);
                row.Children().Append(visual);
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
        int32_t first = -1;
        for (uint32_t i = 0; i < checkedItems.size(); ++i)
        {
            if (!checkedItems[i]) continue;
            if (first == -1) first = int32_t(i);
            selection.push_back(snapshot.GetAt(i));
        }
        using Args = Controls::ItemsPickedEventArgs;
        auto args = make<ItemsPickedEventArgs>();
        for (auto const& item : selection)
        {
            auto it = std::find_if(previous.begin(), previous.end(), [&](auto const& v) { return same_item(item, v); });
            if (it == previous.end()) args.AddedItems().Append(item);
            else previous.erase(it);
        }
        args.RemovedItems().ReplaceAll(previous);
        synchronize(selection, true, first);
        if (!indexRequest) complete(SelectedItems().GetView());
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ListPickerFlyout, Args>>(
            L"Microsoft.UI.Xaml.Controls.ListPickerFlyout.ItemsPicked", get_strong().as<Controls::ListPickerFlyout>(), args);
        Hide();
    }

    void ListPickerFlyout::dismissed()
    {
        for (auto const& entry : visuals)
        {
            auto item = rows.get().GetAt(entry.index);
            if (auto row = entry.row.get(); row && row.Children().Size() > 1) row.Children().RemoveAtEnd();
            if (auto container = entry.container.get(); container && !container.Content()) container.Content(item);
        }
        visuals.clear();
        rows.set(nullptr);
        checks.clear();
        checkedItems.clear();
        itemsOwner = {};
        // Dismissing without a choice leaves the original index intact.
        if (std::exchange(indexRequest, false)) complete(box_value(SelectedIndex()));
        else PickerFlyoutBase::dismissed();
    }

    ListPickerFlyout::List ListPickerFlyout::SelectedItems() { return selectionList.get(); }

    int32_t ListPickerFlyout::DefaultSelectedIndex() { return -1; }

    winrt::Windows::Foundation::IAsyncOperation<ListPickerFlyout::Result> ListPickerFlyout::ShowAtAsync(Xaml::FrameworkElement const& target)
    {
        return show<Result>(target);
    }

    bool ListPickerFlyout::ShouldShowConfirmationButtons()
    {
        return SelectionMode() == ListPickerFlyoutSelectionMode::Multiple;
    }
}

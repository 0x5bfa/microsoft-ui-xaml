// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsView/ItemsView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SelectionModel/SelectionModel.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsView/ItemsViewItemInvokedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ItemsViewAutomationPeer/ItemsViewAutomationPeer.mux.h"
#include "Controls.ItemsViewSelectionChangedEventArgs.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Multi = Controls::ItemContainerMultiSelectMode;
        using SelectMode = Controls::ItemContainerUserSelectMode;
        using InvokeMode = Controls::ItemContainerUserInvokeMode;
        using AP = Automation::AutomationProperties;
        template<class Args> using ViewHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::ItemsView, Args>;
    }

    ItemsView::Peer ItemsView::OnCreateAutomationPeer()
    {
        return Automation::Peers::ItemsViewAutomationPeer(self().as<Controls::ItemsView>());
    }

    bool ItemsView::IsSelected(int32_t index)
    {
        auto selected = model().IsSelected(index);
        return selected && selected.Value();
    }

    void ItemsView::InvertSelection()
    {
        if (!repeater()) return;
        auto selected = model().SelectedIndices();
        // Work from the end so that changing higher indices never invalidates
        // lower positions in the selected view.
        auto last = count() - 1;
        auto selectRange = [&](int32_t first)
        {
            if (first <= last)
                model().SelectRange(Controls::IndexPath::CreateFrom(first), Controls::IndexPath::CreateFrom(last));
        };
        for (auto i = selected.Size(); i > 0; --i)
        {
            auto item = selected.GetAt(i - 1);
            auto index = item.GetAt(0);
            selectRange(index + 1);
            model().DeselectAt(item);
            last = index - 1;
        }
        selectRange(0);
    }

    void ItemsView::configure(Item const& item, bool clear)
    {
        auto mode = SelectionMode();
        if (bool(item.CanUserInvoke() & InvokeMode::Auto))
            item.CanUserInvoke(clear ? InvokeMode::Auto : InvokeMode::Auto |
                (IsItemInvokedEnabled() ? InvokeMode::UserCanInvoke : InvokeMode::UserCannotInvoke));
        if (bool(item.MultiSelectMode() & Multi::Auto))
            item.MultiSelectMode(clear ? Multi::Auto : Multi::Auto |
                (mode == Mode::Extended ? Multi::Extended : mode == Mode::Multiple ? Multi::Multiple : Multi::Single));
        if (bool(item.CanUserSelect() & SelectMode::Auto))
            item.CanUserSelect(clear ? SelectMode::Auto : SelectMode::Auto |
                (mode == Mode::None ? SelectMode::UserCannotSelect : SelectMode::UserCanSelect));
    }

    void ItemsView::prepare_item(Visual const& element, int32_t index)
    {
        auto item = element.try_as<Item>();
        if (!item) throw hresult_invalid_argument(L"ItemTemplate's root element must be an ItemContainer.");
        if (subscriptions.contains(get_abi(item))) return;
        configure(item);
        if (item.IsSelected() && !IsSelected(index) && SelectionMode() != Mode::None) Select(index);
        item.IsSelected(IsSelected(index));
        AP::SetPositionInSet(item, index + 1);
        AP::SetSizeOfSet(item, count());
        auto part = repeater();
        if (!part || part.GetElementIndex(item) != index) return;

        auto sub = std::make_unique<Subscription>();
        sub->item = item;
        auto weak = get_weak();
        sub->key = item.KeyDown(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto view = weak.get()) view->navigate(args);
        });
        sub->focus = item.GettingFocus(auto_revoke, [weak](auto const& sender, auto const& args)
        {
            if (auto view = weak.get()) view->getting_focus(sender, args);
        });
        sub->invoked = item.ItemInvoked(auto_revoke, [weak](auto const& sender, auto const& args)
        {
            if (auto view = weak.get()) view->invoke_item(sender, args);
        });
        sub->selected = item.RegisterPropertyChangedCallback(Item::IsSelectedProperty(),
            [weak](Xaml::DependencyObject const& sender, auto const&)
        {
            if (auto view = weak.get()) view->selected_changed(sender.as<Item>());
        });
        subscriptions.emplace(get_abi(item), std::move(sub));
    }

    void ItemsView::clear_item(Visual const& element)
    {
        auto item = element.try_as<Item>();
        if (!item) return;
        subscriptions.erase(get_abi(item));
        if (bringTarget.get() == element) finish_bring();
        configure(item, true);
        item.IsSelected(false);
        item.ClearValue(AP::PositionInSetProperty());
        item.ClearValue(AP::SizeOfSetProperty());
    }

    void ItemsView::deselect_preserving_anchor(int32_t index)
    {
        auto anchorIndex = model().AnchorIndex();
        Deselect(index);
        if (anchorIndex) model().AnchorIndex(anchorIndex);
    }

    void ItemsView::selected_changed(Item const& item)
    {
        auto part = repeater();
        auto index = part ? part.GetElementIndex(item) : -1;
        if (index < 0 || index >= count() || IsSelected(index) == item.IsSelected()) return;
        if (!item.IsSelected()) deselect_preserving_anchor(index);
        else if (SelectionMode() == Mode::None) item.IsSelected(false);
        else Select(index);
    }

    void ItemsView::selection_changed()
    {
        if (get_self<SelectionModel>(model())->SelectionInvalidatedDueToCollectionChange())
        {
            // source_changed runs after ItemsRepeater has reindexed its children.
            pendingSelection = true;
            return;
        }
        sync_selection();
    }

    void ItemsView::sync_selection()
    {
        pendingSelection = false;
        update(SelectedItemDescriptor, Source::Local, model().SelectedItem());
        if (auto part = repeater())
        {
            for (auto const& child : node(part).children())
            {
                auto item = child.try_as<Item>();
                auto index = part.GetElementIndex(child);
                if (!item || index < 0 || index >= count()) continue;
                bool selected = IsSelected(index);
                if (selected && interacting && bool(item.CanUserSelect() & SelectMode::UserCannotSelect))
                    deselect_preserving_anchor(index);
                else if (item.IsSelected() != selected) item.IsSelected(selected);
            }
        }
        using Event = Automation::Peers::AutomationEvents;
        if (Automation::Peers::AutomationPeer::ListenerExists(Event::SelectionPatternOnInvalidated))
            if (auto target = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()))
                target.RaiseAutomationEvent(Event::SelectionPatternOnInvalidated);
        using Args = Controls::ItemsViewSelectionChangedEventArgs;
        raise<ViewHandler<Args>>(L"Microsoft.UI.Xaml.Controls.ItemsView.SelectionChanged",
            self().as<Controls::ItemsView>(), make<ItemsViewSelectionChangedEventArgs>());
    }

    void ItemsView::invoke_item(Item const& item, Controls::ItemContainerInvokedEventArgs const& args)
    {
        auto trigger = args.InteractionTrigger();
        if (trigger == Trigger::PointerPressed) return;
        auto part = repeater();
        auto index = part ? part.GetElementIndex(item) : -1;
        if (index < 0 || index >= count()) return;
        bool handled = args.Handled();
        if (trigger == Trigger::PointerReleased || trigger == Trigger::SpaceKey || trigger == Trigger::EnterKey)
        {
            current.get().Select(index);
            update_reference(true);
            bool pointer = trigger == Trigger::PointerReleased;
            handled |= item.Focus(pointer ? Xaml::FocusState::Pointer : Xaml::FocusState::Keyboard);
            if (pointer) bring(index, nullptr, false);
            if (part.GetElementIndex(item) == index) interact(index, trigger, false);
        }
        bool none = SelectionMode() == Mode::None;
        bool invokeAllowed = none ? trigger != Trigger::DoubleTap : trigger != Trigger::Tap && trigger != Trigger::SpaceKey;
        auto permitted = item.CanUserInvoke() & (InvokeMode::UserCannotInvoke | InvokeMode::UserCanInvoke);
        if (!args.Handled() && trigger != Trigger::PointerReleased && invokeAllowed && IsItemInvokedEnabled() &&
            permitted == InvokeMode::UserCanInvoke && part.GetElementIndex(item) == index && index < count())
        {
            using Args = Controls::ItemsViewItemInvokedEventArgs;
            auto data = sourceView.get().GetAt(index);
            raise<ViewHandler<Args>>(L"Microsoft.UI.Xaml.Controls.ItemsView.ItemInvoked",
                self().as<Controls::ItemsView>(), make<ItemsViewItemInvokedEventArgs>(data));
        }
        args.Handled(handled);
    }

    void ItemsView::interact(int32_t index, Trigger trigger, bool focus)
    {
        auto mode = SelectionMode();
        if (mode == Mode::None || index < 0 || index >= count()) return;
        bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        struct Restore
        {
            bool& value;
            bool old;
            ~Restore() { value = old; }
        } restore{ interacting, std::exchange(interacting, true) };
        auto selected = model();
        auto path = Controls::IndexPath::CreateFrom(index);
        auto toggle = [&]
        {
            if (IsSelected(index)) selected.DeselectAt(path);
            else selected.SelectAt(path);
        };
        if (mode == Mode::Single)
        {
            if (!ctrl) selected.SelectAt(path);
            else if (!focus) toggle();
        }
        else if (mode == Mode::Multiple)
        {
            if (!shift)
            {
                if (!focus) toggle();
                return;
            }
            if (auto start = selected.AnchorIndex())
            {
                bool anchorSelected = IsSelected(start.GetAt(0));
                if (focus || anchorSelected != IsSelected(index))
                {
                    if (anchorSelected) selected.SelectRangeFromAnchorTo(path);
                    else selected.DeselectRangeFromAnchorTo(path);
                }
            }
        }
        else if (shift)
        {
            if (auto start = selected.AnchorIndex())
            {
                if (!(ctrl && focus))
                {
                    selected.ClearSelection();
                    selected.AnchorIndex(start);
                }
                selected.SelectRangeFromAnchorTo(path);
            }
        }
        else if (ctrl)
        {
            if (!focus) toggle();
        }
        else if (focus || !IsSelected(index))
        {
            selected.ClearSelection();
            selected.SelectAt(path);
        }
        else if (trigger != Trigger::EnterKey)
        {
            if (selected.SelectedIndices().Size() > 1)
            {
                get_self<SelectionModel>(selected)->ClearSelection(false, false);
                selected.SelectAt(path);
            }
            else selected.AnchorIndex(path);
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ItemsViewAutomationPeer::Object ItemsViewAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        auto view = Owner().try_as<Controls::ItemsView>();
        if (view && pattern == Pattern::Selection && view.SelectionMode() != Controls::ItemsViewSelectionMode::None)
            return get_strong().as<Automation::Provider::ISelectionProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    bool ItemsViewAutomationPeer::CanSelectMultiple()
    {
        using Mode = Controls::ItemsViewSelectionMode;
        auto view = Owner().try_as<Controls::ItemsView>();
        return view && (view.SelectionMode() == Mode::Multiple || view.SelectionMode() == Mode::Extended);
    }

    com_array<ItemsViewAutomationPeer::Provider> ItemsViewAutomationPeer::GetSelection()
    {
        std::vector<Provider> providers;
        if (auto view = Owner().try_as<Controls::ItemsView>())
        {
            auto impl = get_self<Controls::implementation::ItemsView>(view);
            if (auto repeater = impl->repeater())
                for (auto const& path : impl->model().SelectedIndices())
                    if (auto item = repeater.TryGetElement(path.GetAt(0)))
                        if (auto target = CreatePeerForElement(item)) providers.push_back(ProviderFromPeer(target));
        }
        return com_array<Provider>(providers);
    }
}

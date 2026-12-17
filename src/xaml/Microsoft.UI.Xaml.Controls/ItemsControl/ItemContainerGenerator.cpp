// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemContainerGenerator.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ItemsChangedEventArgs/ItemsChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemsControl.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_ITEMCONTAINERGENERATOR
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemsControl.cpp"
#undef WINUI_XAML_FROM_ITEMCONTAINERGENERATOR

    ItemContainerGenerator::Position ItemContainerGenerator::GeneratorPositionFromIndex(int32_t index)
    {
        auto value = source();
        if (index < 0 || uint32_t(index) >= value.Items().Size()) return { -1, 0 };
        auto& slots = get_self<ItemsControl>(value)->slots;
        Position result{ -1, 0 };
        for (int32_t i = 0; i <= index; ++i)
        {
            if (size_t(i) < slots.size() && slots[i]) { ++result.Index; result.Offset = 0; }
            else ++result.Offset;
        }
        return result;
    }

    int32_t ItemContainerGenerator::IndexFromGeneratorPosition(Position const& position)
    {
        auto value = source();
        auto& slots = get_self<ItemsControl>(value)->slots;
        int64_t index = -1;
        if (position.Index == -1 && position.Offset < 0) index = value.Items().Size();
        else if (position.Index >= 0)
        {
            auto wanted = position.Index;
            for (size_t i = 0; i < slots.size(); ++i)
                if (slots[i] && !wanted--) { index = i; break; }
            if (index < 0) return -1;
        }
        else if (position.Index < -1) return -1;
        index += position.Offset;
        return index >= 0 && index < value.Items().Size() ? int32_t(index) : -1;
    }

    void ItemContainerGenerator::StartAt(Position const& position, Direction direction, bool allowRealized)
    {
        if (step) throw hresult_illegal_method_call();
        auto index = IndexFromGeneratorPosition(position);
        auto increment = direction == Direction::Forward ? 1 : -1;
        if (position.Index == -1 && !position.Offset)
            index = increment > 0 ? 0 : int32_t(source().Items().Size()) - 1;
        else if (index >= 0 && !position.Offset && !allowRealized) index += increment;
        cursor = index;
        step = increment;
    }

    ItemContainerGenerator::Container ItemContainerGenerator::GenerateNext(bool& isNewlyRealized)
    {
        if (!step) throw hresult_illegal_method_call();
        auto value = source();
        isNewlyRealized = false;
        if (cursor < 0 || uint32_t(cursor) >= value.Items().Size()) return nullptr;
        auto index = cursor;
        cursor += step;
        auto item = value.ContainerFromIndex(index);
        if (item) return item;
        isNewlyRealized = true;
        return get_self<ItemsControl>(value)->realize(index, false);
    }

    void ItemContainerGenerator::PrepareItemContainer(Container const& container)
    {
        auto value = source();
        if (value.IndexFromContainer(container) < 0) throw hresult_invalid_argument();
        auto owner = get_self<ItemsControl>(value);
        owner->overridable().PrepareContainerForItemOverride(container, value.ItemFromContainer(container));
    }

    void ItemContainerGenerator::RemoveAll()
    {
        auto value = source();
        auto owner = get_self<ItemsControl>(value);
        owner->clear_slots();
        owner->recycled.clear();
        Stop();
    }

    void ItemContainerGenerator::Remove(Position const& start, int32_t count) { release(start, count, false); }
    void ItemContainerGenerator::Recycle(Position const& start, int32_t count) { release(start, count, true); }

    void ItemContainerGenerator::release(Position const& start, int32_t count, bool recycle)
    {
        auto value = source();
        auto owner = get_self<ItemsControl>(value);
        auto index = IndexFromGeneratorPosition(start);
        if (index < 0 || start.Offset || count < 0 || size_t(index) + size_t(count) > owner->slots.size())
            throw hresult_invalid_argument();
        for (int32_t i = 0; i < count; ++i)
            if (!owner->slots[index + i]) throw hresult_invalid_argument();
        for (int32_t i = 0; i < count; ++i)
        {
            auto slot = std::move(owner->slots[index + i]);
            auto container = slot->container.get();
            auto item = slot->item.get();
            if (auto panel = owner->panel.get())
            {
                uint32_t position{};
                if (panel.Children().IndexOf(container.as<Xaml::UIElement>(), position)) panel.Children().RemoveAt(position);
            }
            owner->overridable().ClearContainerForItemOverride(container, item);
            if (recycle && item != container)
            {
                slot->item.set(nullptr);
                slot->header = {};
                owner->recycled.push_back(std::move(slot));
            }
        }
    }

    void ItemContainerGenerator::notify(winrt::Windows::Foundation::Collections::IVectorChangedEventArgs const& args)
    {
        using Change = winrt::Windows::Foundation::Collections::CollectionChange;
        using Action = Interop::NotifyCollectionChangedAction;
        auto change = args.CollectionChange();
        auto action = change == Change::ItemInserted ? Action::Add : change == Change::ItemRemoved ?
            Action::Remove : change == Change::ItemChanged ? Action::Replace : Action::Reset;
        auto index = int32_t(args.Index());
        auto position = GeneratorPositionFromIndex(index);
        if (change == Change::ItemRemoved && position.Index < 0 && !position.Offset) position = { index, 0 };
        auto info = make<Primitives::implementation::ItemsChangedEventArgs>(int32_t(action), position,
            action == Action::Reset ? 0 : 1, ContainerFromIndex(index) ? 1 : 0);
        changed.notify(get_strong().as<Controls::ItemContainerGenerator>(), info);
    }

    ItemContainerGenerator::ItemContainerGenerator(Controls::ItemsControl const& value) : owner(value) {}

    event_token ItemContainerGenerator::ItemsChanged(Handler const& value) { return changed.add(value); }

    void ItemContainerGenerator::ItemsChanged(event_token const& token) noexcept { changed.remove(token); }

    winrt::Windows::Foundation::IInspectable ItemContainerGenerator::ItemFromContainer(Container const& value) { return source().ItemFromContainer(value); }

    ItemContainerGenerator::Container ItemContainerGenerator::ContainerFromItem(IInspectable const& value) { return source().ContainerFromItem(value); }

    int32_t ItemContainerGenerator::IndexFromContainer(Container const& value) { return source().IndexFromContainer(value); }

    ItemContainerGenerator::Container ItemContainerGenerator::ContainerFromIndex(int32_t index) { return source().ContainerFromIndex(index); }

    Controls::ItemContainerGenerator ItemContainerGenerator::GetItemContainerGeneratorForPanel(Controls::Panel const& panel)
    {
        return panel && panel == source().ItemsPanelRoot() ? get_strong().as<Controls::ItemContainerGenerator>() : nullptr;
    }

    void ItemContainerGenerator::Stop() { step = 0; }

    Controls::ItemsControl ItemContainerGenerator::source()
    {
        auto value = owner.get();
        if (!value) throw hresult_error(RO_E_CLOSED);
        return value;
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewPersistenceHelper/ListViewPersistenceHelper.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsPresenter/ItemsPresenter.mux.h"

#include <winrt/Windows.Security.Cryptography.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Buffer = winrt::Windows::Security::Cryptography::CryptographicBuffer;
        using Reader = winrt::Windows::Storage::Streams::DataReader;
        using Writer = winrt::Windows::Storage::Streams::DataWriter;
        // Phone Blue persisted a UTF-8 key and a logical offset in a versioned
        // DataWriter buffer. Keep the field order and enum ordinals stable.
        enum class Part : int32_t { Other, Header, Footer, Item, GroupHeader };
        constexpr int32_t formatVersion = 1;
    }

    hstring ListViewPersistenceHelper::GetRelativeScrollPosition(Controls::ListViewBase const& view,
        Controls::ListViewItemToKeyHandler const& toKey)
    {
        if (!view || !toKey || !view.ItemsPanelRoot()) throw hresult_invalid_argument();
        auto panel = view.ItemsPanelRoot();
        auto stack = panel.try_as<Controls::ItemsStackPanel>();
        if (!stack && !panel.try_as<Controls::ItemsWrapGrid>()) throw hresult_error(E_FAIL);
        auto source = get_self<ListViewBase>(view);
        auto viewer = source->scroll_host();
        auto host = source->items_presenter();
        auto parts = host ? get_self<ItemsPresenter>(host)->children() : mux::runtime::Visuals{};
        bool across = source->horizontal();
        auto start = [across](Xaml::UIElement const& child)
        {
            auto r = ListViewBase::node(child).absolute();
            return double(across ? r.X : r.Y);
        };
        double offset{};
        Part part = Part::Other;
        hstring key;
        if (viewer && parts.size() == 3)
        {
            double edge = start(viewer);
            if (edge < start(panel))
            {
                part = Part::Header;
                offset = edge - start(parts.front());
            }
            else if (parts.back().Visibility() == Xaml::Visibility::Visible && edge >= start(parts.back()))
            {
                part = Part::Footer;
                offset = edge - start(parts.back());
            }
            else
            {
                auto index = source->first_visible();
                auto container = view.ContainerFromIndex(index);
                auto row = container.try_as<Xaml::UIElement>();
                if (row)
                {
                    auto item = view.ItemFromContainer(container);
                    part = Part::Item;
                    if (auto group = view.GroupHeaderContainerFromItemContainer(container).try_as<Controls::ListViewBaseHeaderItem>();
                        group && start(row) > edge && start(group) <= edge)
                    {
                        part = Part::GroupHeader;
                        item = group.Content();
                        row = group;
                    }
                    if (stack && stack.ItemsUpdatingScrollMode() == ItemsUpdatingScrollMode::KeepLastItemInView)
                        edge += across ? viewer.ViewportWidth() : viewer.ViewportHeight();
                    offset = edge - start(row);
                    if (item) key = toKey(item);
                    if (key.empty()) { part = Part::Other; offset = 0; }
                }
            }
        }
        Writer writer;
        writer.WriteInt32(formatVersion);
        writer.WriteInt32(int32_t(part));
        writer.WriteDouble(offset);
        writer.WriteUInt32(writer.MeasureString(key));
        writer.WriteString(key);
        return Buffer::EncodeToBase64String(writer.DetachBuffer());
    }

    winrt::Windows::Foundation::IAsyncAction ListViewPersistenceHelper::SetRelativeScrollPositionAsync(
        Controls::ListViewBase view, hstring position, Controls::ListViewKeyToItemHandler toItem)
    {
        if (!view || !toItem) throw hresult_invalid_argument();
        auto reader = Reader::FromBuffer(Buffer::DecodeFromBase64String(position));
        if (reader.ReadInt32() != formatVersion) co_return;
        auto part = Part(reader.ReadInt32());
        double offset = reader.ReadDouble();
        auto length = reader.ReadUInt32();
        if (!std::isfinite(offset) || length > reader.UnconsumedBufferLength()) throw hresult_invalid_argument();
        auto key = reader.ReadString(length);
        if (part == Part::Other) co_return;
        auto weak = make_weak(view);
        view = nullptr;
        IInspectable item{ nullptr };
        if (part == Part::Item || part == Part::GroupHeader)
        {
            if (key.empty()) co_return;
            item = co_await toItem(key);
            if (!item) co_return;
        }
        else if (part != Part::Header && part != Part::Footer) co_return;
        if (auto target = weak.get())
        {
            auto source = get_self<ListViewBase>(target);
            source->restore_scroll(item, part == Part::Header, part == Part::Footer, offset);
        }
    }
}

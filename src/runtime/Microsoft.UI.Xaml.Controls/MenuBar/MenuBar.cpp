// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuBar/MenuBar.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuBarItem/MenuBarItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemCollection/ItemCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsPanelTemplate/ItemsPanelTemplate.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/MenuBarAutomationPeer/MenuBarAutomationPeer.mux.h"

// MenuBar and MenuBarItem expose typed observable collections. Use the same
// tracked storage and notification arguments as ItemsControl.
namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    namespace vectors = winrt::Windows::Foundation::Collections;

    template<class T> struct MenuVector;
    template<class T> using MenuVectorBase = TrackedVector<MenuVector<T>, T,
        winrt::implements<MenuVector<T>, vectors::IVector<T>, vectors::IIterable<T>, vectors::IObservableVector<T>,
            ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>;

    template<class T> struct MenuVector : MenuVectorBase<T>
    {
        using Base = MenuVectorBase<T>;
        using Handler = vectors::VectorChangedEventHandler<T>;
        using Change = vectors::CollectionChange;

        MenuVector()
        {
            this->validate = [](auto const&, auto const& values)
            {
                std::set<T> unique;
                for (auto const& item : values)
                    if (!item || !unique.insert(item).second) throw hresult_invalid_argument();
            };
        }

        event_token VectorChanged(Handler const& handler) { return events.add(handler); }
        void VectorChanged(event_token const& token) noexcept { events.remove(token); }
        void SetAt(uint32_t index, T const& item)
        {
            Base::SetAt(index, item);
            notify(Change::ItemChanged, index);
        }
        void InsertAt(uint32_t index, T const& item)
        {
            Base::InsertAt(index, item);
            notify(Change::ItemInserted, index);
        }
        void Append(T const& item) { InsertAt(this->Size(), item); }
        void RemoveAt(uint32_t index)
        {
            Base::RemoveAt(index);
            notify(Change::ItemRemoved, index);
        }
        void RemoveAtEnd() { RemoveAt(this->Size() - 1); }
        void Clear() { Base::Clear(); notify(Change::Reset, 0); }
        void ReplaceAll(array_view<T const> values) { Base::ReplaceAll(values); notify(Change::Reset, 0); }

    private:
        CollectionEvent<Handler> events{ this->tracking };
        void notify(Change change, uint32_t index)
        {
            events.notify(this->get_strong().template as<vectors::IObservableVector<T>>(), make<ItemCollection::ChangeArgs>(change, index));
        }
    };

    MenuBar::MenuBar()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::MenuBar>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }

    Object MenuBar::initial(Property const& key)
    {
        if (&key == &IsTabStopDescriptor) return box_value(false);
        if (&key == &TabFocusNavigationDescriptor) return box_value(Input::KeyboardNavigationMode::Once);
        if (&key != &ItemsDescriptor) return Control::initial(key);
        auto list = make_self<MenuVector<Controls::MenuBarItem>>();
        list->changed = [weak = get_weak()](auto const& old, auto const& next)
        {
            if (auto bar = weak.get())
            {
                using AP = Automation::AutomationProperties;
                for (auto const& item : old)
                    if (std::find(next.begin(), next.end(), item) == next.end())
                    {
                        auto& value = node(item);
                        value.update(descriptor(AP::PositionInSetProperty()), Source::Inherited, std::nullopt);
                        value.update(descriptor(AP::SizeOfSetProperty()), Source::Inherited, std::nullopt);
                    }
                bar->refresh();
            }
        };
        auto result = list.as<vectors::IVector<Controls::MenuBarItem>>();
        initialize(key, result);
        return result;
    }

    MenuBar::Visual MenuBar::default_content()
    {
        Controls::Grid root;
        root.Name(L"LayoutRoot");
        get_self<Xaml::implementation::FrameworkElement>(root.as<Element>())->scopeRoot = true;
        Controls::ItemsControl content;
        content.Name(L"ContentRoot");
        content.IsTabStop(false);
        Controls::ItemsPanelTemplate panel;
        get_self<ItemsPanelTemplate>(panel)->build = []
        {
            Controls::StackPanel row;
            row.Orientation(Controls::Orientation::Horizontal);
            return row;
        };
        content.ItemsPanel(panel);
        root.Children().Append(content);
        return root;
    }

    void MenuBar::OnApplyTemplate()
    {
        if (auto content = GetTemplateChild(L"ContentRoot").try_as<Controls::ItemsControl>())
        {
            content.XYFocusKeyboardNavigation(Input::XYFocusKeyboardNavigationMode::Enabled);
            contentRoot = content;
            refresh();
        }
    }

    void MenuBar::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            if (auto content = contentRoot.get()) content.ItemsSource(nullptr);
            contentRoot = {};
        }
        Control::replaced(key, old, next);
    }

    void MenuBar::refresh()
    {
        update_positions();
        if (auto content = contentRoot.get())
        {
            auto source = make<ObjectVector<Object>>();
            std::vector<Object> values;
            for (auto const& item : Items()) values.push_back(item);
            source.ReplaceAll(values);
            content.ItemsSource(source);
        }
    }

    void MenuBar::update_positions()
    {
        using AP = Automation::AutomationProperties;
        auto list = Items();
        int32_t size{}, position{};
        for (auto const& item : list) if (item.Visibility() == Xaml::Visibility::Visible) ++size;
        for (auto const& item : list)
        {
            bool visible = item.Visibility() == Xaml::Visibility::Visible;
            auto& value = node(item);
            value.update(descriptor(AP::PositionInSetProperty()), Source::Inherited, box_value(visible ? ++position : -1));
            value.update(descriptor(AP::SizeOfSetProperty()), Source::Inherited, box_value(visible ? size : -1));
        }
    }

    MenuBar::Peer MenuBar::OnCreateAutomationPeer()
    {
        return Automation::Peers::MenuBarAutomationPeer(self().as<Controls::MenuBar>());
    }

    Object MenuBarItem::initial(Property const& key)
    {
        if (&key != &ItemsDescriptor) return Control::initial(key);
        auto list = make_self<MenuVector<Controls::MenuFlyoutItemBase>>();
        list->changed = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto item = weak.get()) item->refresh();
        };
        auto result = list.as<vectors::IVector<Controls::MenuFlyoutItemBase>>();
        initialize(key, result);
        return result;
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    collections::IVector<AutomationPeer::Peer> MenuBarAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        if (auto bar = Owner().try_as<Controls::MenuBar>())
            for (auto const& item : bar.Items())
                if (item.Visibility() == Xaml::Visibility::Visible)
                    if (auto child = FrameworkElementAutomationPeer::CreatePeerForElement(item))
                    {
                        child.SetParent(get_strong().as<Peer>());
                        result.Append(child);
                    }
        return result;
    }
}

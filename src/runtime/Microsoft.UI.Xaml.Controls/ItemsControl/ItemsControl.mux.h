// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/ItemContainerGenerator/ItemContainerGenerator.mux.h"

#include "Controls.ItemsControl.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsControl : generated::ItemsControlT<ItemsControl>
    {
        using Groups = winrt::Windows::Foundation::Collections::IObservableVector<Controls::GroupStyle>;
        using Change = winrt::Windows::Foundation::Collections::IVectorChangedEventArgs;
        using Container = Xaml::DependencyObject;
        using Observable = winrt::Windows::Foundation::Collections::IObservableVector<Object>;
        ~ItemsControl();
        Peer OnCreateAutomationPeer() override;
        Controls::ItemCollection Items();
        Controls::ItemContainerGenerator ItemContainerGenerator();
        Groups GroupStyle();
        Controls::Panel ItemsPanelRoot() { return panel.get(); }
        Container GroupHeaderContainerFromItemContainer(Container const&);
        Object ItemFromContainer(Container const&);
        Container ContainerFromItem(Object const&);
        int32_t IndexFromContainer(Container const&);
        Container ContainerFromIndex(int32_t);
        static Controls::ItemsControl GetItemsOwner(Container const&);
        static Controls::ItemsControl ItemsControlFromItemContainer(Container const&);
        virtual bool IsItemItsOwnContainerOverride(Object const& item) { return !!item.try_as<Visual>(); }
        virtual Container GetContainerForItemOverride() { return Controls::ContentPresenter{}; }
        virtual void PrepareContainerForItemOverride(Container const&, Object const&);
        virtual void ClearContainerForItemOverride(Container const&, Object const&);
        virtual void OnItemsChanged(Object const&) {}
        virtual void OnItemContainerStyleChanged(Xaml::Style const&, Xaml::Style const&) {}
        virtual void OnItemContainerStyleSelectorChanged(Controls::StyleSelector const&, Controls::StyleSelector const&) {}
        virtual void OnItemTemplateChanged(Xaml::DataTemplate const&, Xaml::DataTemplate const&) {}
        virtual void OnItemTemplateSelectorChanged(Controls::DataTemplateSelector const&, Controls::DataTemplateSelector const&) {}
        virtual void OnGroupStyleSelectorChanged(Controls::GroupStyleSelector const&, Controls::GroupStyleSelector const&) {}
        void replaced(Property const&, Object const&, Object const&) override;
        Visual default_content() override;
        virtual void refresh_items();
        virtual void items_changed(Change const&);
        void generate(Controls::Panel const& target);
    protected:
        struct Slot
        {
            explicit Slot(mux::runtime::Lifetime& lifetime) : item(lifetime), container(lifetime) {}
            mux::runtime::tracker_ref<Object> item;
            mux::runtime::tracker_ref<Container> container;
            weak_ref<Container> header;
        };
        friend struct implementation::ItemContainerGenerator;
        std::vector<std::unique_ptr<Slot>> slots, recycled;
        mux::runtime::tracker_ref<Controls::ItemContainerGenerator> generator{ tracking };
        mux::runtime::tracker_ref<Controls::Panel> panel{ tracking };
        void clear_slots();
        virtual Container realize(uint32_t index, bool prepare = true);
    private:
        void source_changed(Object const&, Object const&);
        void disconnect(Object const&);
        void synchronize(Change const& = nullptr);
        mux::runtime::tracker_ref<Controls::ItemCollection> items{ tracking };
        mux::runtime::tracker_ref<Groups> groups{ tracking };
        event_token vectorToken{}, collectionToken{};
        bool refreshing{}, refreshAgain{};
    };
}

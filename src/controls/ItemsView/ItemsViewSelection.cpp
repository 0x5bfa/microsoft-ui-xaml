// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ItemsView/ItemsView.h"
#include "controls/SelectionModel/SelectionModel.h"
#include "controls/ItemsView/ItemsViewItemInvokedEventArgs.h"
#include "controls/ItemsView/ItemsViewAutomationPeer/ItemsViewAutomationPeer.h"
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

#define WINUI_XAML_FROM_ITEMSVIEWSELECTION
#include "controls/ItemsView/ItemsView.cpp"
#undef WINUI_XAML_FROM_ITEMSVIEWSELECTION
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_ITEMSVIEWSELECTION
#include "controls/ItemsView/ItemsViewAutomationPeer/ItemsViewAutomationPeer.cpp"
#undef WINUI_XAML_ITEMSVIEWSELECTION
}

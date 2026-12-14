// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/NonVirtualizingLayout/NonVirtualizingLayout.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct BreadcrumbLayout : NonVirtualizingLayout
    {
        explicit BreadcrumbLayout(Controls::BreadcrumbBar const& bar) : m_bar(bar) {}
        Size MeasureOverride(TypedContext const&, Size const&) override;
        Size ArrangeOverride(TypedContext const&, Size const&) override;

    private:
        using Children = winrt::Windows::Foundation::Collections::IVectorView<Xaml::UIElement>;
        int GetFirstBreadcrumbBarItemToArrange(Children const&, Size const&, bool& constrainedAncestor);
        float GetBreadcrumbBarItemsHeight(Children const&, int firstItemToRender);

        weak_ref<Controls::BreadcrumbBar> m_bar;
        bool m_ellipsisIsRendered{};
        int m_firstRenderedItemIndexAfterEllipsis{};
    };
}

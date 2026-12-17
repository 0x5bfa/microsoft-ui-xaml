// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#include "pch.h"
#include "CustomGrid.h"
#include "CustomGrid.g.cpp"

namespace winrt::Private::Tests::Controls::GridIntegrationTests::implementation
{
    void CustomGrid::ArrangeWithoutMeasure(Windows::Foundation::Size const& finalSize)
    {
        ArrangeOverride(finalSize);
    }

    Windows::Foundation::Size CustomGrid::ArrangeOverride(Windows::Foundation::Size const& finalSize)
    {
        return m_inner.as<Microsoft::UI::Xaml::IFrameworkElementOverrides>().ArrangeOverride(finalSize);
    }
}

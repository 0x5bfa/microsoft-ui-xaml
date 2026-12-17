// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/AnimatedIcon/visuals/AnimatedAcceptVisualSource.h"
#include "controls/AnimatedIcon/visuals/AnimatedBackVisualSource.h"
#include "controls/AnimatedIcon/visuals/AnimatedChevronDownSmallVisualSource.h"
#include "controls/AnimatedIcon/visuals/AnimatedChevronRightDownSmallVisualSource.h"
#include "controls/AnimatedIcon/visuals/AnimatedChevronUpDownSmallVisualSource.h"
#include "controls/AnimatedIcon/visuals/AnimatedFindVisualSource.h"
#include "controls/AnimatedIcon/visuals/AnimatedGlobalNavigationButtonVisualSource.h"
#include "controls/AnimatedIcon/visuals/AnimatedSettingsVisualSource.h"
#include <winrt/Windows.Foundation.Metadata.h>
#include <winrt/Windows.Graphics.Effects.h>
#include <windows.graphics.interop.h>
#include <windows.graphics.effects.interop.h>
#include <d2d1_1.h>

namespace mux::animated
{
    using namespace winrt::Microsoft::UI::Xaml::Controls;
    using namespace winrt::Windows::Foundation;
    using namespace winrt::Windows::Foundation::Numerics;
    using namespace winrt::Windows::Graphics;
    using namespace winrt::Windows::UI;
    using namespace winrt::Microsoft::UI::Composition;
    using TimeSpan = winrt::Windows::Foundation::TimeSpan;

    class CanvasGeometry : public winrt::implements<CanvasGeometry,
        IGeometrySource2D,
        ::ABI::Windows::Graphics::IGeometrySource2DInterop>
    {
        winrt::com_ptr<ID2D1Geometry> _geometry{ nullptr };

    public:
        CanvasGeometry(winrt::com_ptr<ID2D1Geometry> geometry)
            : _geometry{ geometry }
        { }

        // IGeometrySource2D.
        winrt::com_ptr<ID2D1Geometry> Geometry() { return _geometry; }

        // IGeometrySource2DInterop.
        IFACEMETHODIMP GetGeometry(ID2D1Geometry** value) override
        {
            _geometry.copy_to(value);
            return S_OK;
        }

        // IGeometrySource2DInterop.
        IFACEMETHODIMP TryGetGeometryUsingFactory(ID2D1Factory*, ID2D1Geometry**) override
        {
            return E_NOTIMPL;
        }
    };

#include "controls/AnimatedIcon/visuals/AnimatedAcceptVisualSource.inl"
#include "controls/AnimatedIcon/visuals/AnimatedBackVisualSource.inl"
#include "controls/AnimatedIcon/visuals/AnimatedChevronDownSmallVisualSource.inl"
#include "controls/AnimatedIcon/visuals/AnimatedChevronRightDownSmallVisualSource.inl"
#include "controls/AnimatedIcon/visuals/AnimatedChevronUpDownSmallVisualSource.inl"
#include "controls/AnimatedIcon/visuals/AnimatedFindVisualSource.inl"
#include "controls/AnimatedIcon/visuals/AnimatedGlobalNavigationButtonVisualSource.inl"
#include "controls/AnimatedIcon/visuals/AnimatedSettingsVisualSource.inl"
}

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
#define WINUI_XAML_ICONVISUALS
#include "controls/AnimatedIcon/visuals/AnimatedAcceptVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "controls/AnimatedIcon/visuals/AnimatedBackVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "controls/AnimatedIcon/visuals/AnimatedChevronDownSmallVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "controls/AnimatedIcon/visuals/AnimatedChevronRightDownSmallVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "controls/AnimatedIcon/visuals/AnimatedChevronUpDownSmallVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "controls/AnimatedIcon/visuals/AnimatedFindVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "controls/AnimatedIcon/visuals/AnimatedGlobalNavigationButtonVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "controls/AnimatedIcon/visuals/AnimatedSettingsVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedAcceptVisualSource.h"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedBackVisualSource.h"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedChevronDownSmallVisualSource.h"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedChevronRightDownSmallVisualSource.h"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedChevronUpDownSmallVisualSource.h"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedFindVisualSource.h"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedGlobalNavigationButtonVisualSource.h"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedSettingsVisualSource.h"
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

#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedAcceptVisualSource.inl"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedBackVisualSource.inl"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedChevronDownSmallVisualSource.inl"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedChevronRightDownSmallVisualSource.inl"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedChevronUpDownSmallVisualSource.inl"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedFindVisualSource.inl"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedGlobalNavigationButtonVisualSource.inl"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedSettingsVisualSource.inl"
}

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
#define WINUI_XAML_ICONVISUALS
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedAcceptVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedBackVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedChevronDownSmallVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedChevronRightDownSmallVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedChevronUpDownSmallVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedFindVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedGlobalNavigationButtonVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS

#define WINUI_XAML_ICONVISUALS
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedSettingsVisualSource.cpp"
#undef WINUI_XAML_ICONVISUALS
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedAcceptVisualSource/AnimatedAcceptVisualSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedBackVisualSource/AnimatedBackVisualSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedChevronDownSmallVisualSource/AnimatedChevronDownSmallVisualSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedChevronRightDownSmallVisualSource/AnimatedChevronRightDownSmallVisualSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedChevronUpDownSmallVisualSource/AnimatedChevronUpDownSmallVisualSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedFindVisualSource/AnimatedFindVisualSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedGlobalNavigationButtonVisualSource/AnimatedGlobalNavigationButtonVisualSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedSettingsVisualSource/AnimatedSettingsVisualSource.mux.h"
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

#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedVisuals/AnimatedAcceptVisualSource.inl"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedVisuals/AnimatedBackVisualSource.inl"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedVisuals/AnimatedChevronDownSmallVisualSource.inl"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedVisuals/AnimatedChevronRightDownSmallVisualSource.inl"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedVisuals/AnimatedChevronUpDownSmallVisualSource.inl"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedVisuals/AnimatedFindVisualSource.inl"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedVisuals/AnimatedGlobalNavigationButtonVisualSource.inl"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedVisuals/AnimatedSettingsVisualSource.inl"
}

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
    mux::animated::Animated AnimatedAcceptVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedAcceptVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedAcceptVisualSource::Markers()
    {
        return mux::animated::AnimatedAcceptVisualSource_Markers();
    }

    mux::animated::Animated AnimatedBackVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedBackVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedBackVisualSource::Markers()
    {
        return mux::animated::AnimatedBackVisualSource_Markers();
    }

    mux::animated::Animated AnimatedChevronDownSmallVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedChevronDownSmallVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedChevronDownSmallVisualSource::Markers()
    {
        return mux::animated::AnimatedChevronDownSmallVisualSource_Markers();
    }

    mux::animated::Animated AnimatedChevronRightDownSmallVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedChevronRightDownSmallVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedChevronRightDownSmallVisualSource::Markers()
    {
        return mux::animated::AnimatedChevronRightDownSmallVisualSource_Markers();
    }

    mux::animated::Animated AnimatedChevronUpDownSmallVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedChevronUpDownSmallVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedChevronUpDownSmallVisualSource::Markers()
    {
        return mux::animated::AnimatedChevronUpDownSmallVisualSource_Markers();
    }

    mux::animated::Animated AnimatedFindVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedFindVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedFindVisualSource::Markers()
    {
        return mux::animated::AnimatedFindVisualSource_Markers();
    }

    mux::animated::Animated AnimatedGlobalNavigationButtonVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedGlobalNavigationButtonVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedGlobalNavigationButtonVisualSource::Markers()
    {
        return mux::animated::AnimatedGlobalNavigationButtonVisualSource_Markers();
    }

    mux::animated::Animated AnimatedSettingsVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedSettingsVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedSettingsVisualSource::Markers()
    {
        return mux::animated::AnimatedSettingsVisualSource_Markers();
    }
}

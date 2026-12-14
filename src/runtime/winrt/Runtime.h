// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#define NOMINMAX
#include <windows.h>
#include <d2d1.h>
#include <weakreference.h>
#include <activation.h>
#include <winstring.h>
#include <windows.ui.xaml.hosting.referencetracker.h>
#undef GetCurrentTime
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.Numerics.h>
#include <winrt/Windows.ApplicationModel.Activation.h>
#include <winrt/Windows.ApplicationModel.DataTransfer.h>
#include <winrt/Windows.UI.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Windows.Media.Casting.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Text.h>
#include <winrt/Windows.UI.Xaml.Interop.h>
#include <winrt/Microsoft.UI.Composition.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Microsoft.UI.Input.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Shapes.h>
#include <winrt/Microsoft.UI.Xaml.Controls.AnimatedVisuals.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Automation.Peers.h>
#include <winrt/Microsoft.UI.Xaml.Data.h>
#include <winrt/Microsoft.UI.Xaml.Input.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Microsoft.UI.Xaml.Media.Animation.h>
#include <winrt/Microsoft.UI.Xaml.Media.Media3D.h>

#include <winrt/Windows.System.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Microsoft.UI.Content.h>
#include <winrt/Microsoft.UI.Xaml.Hosting.h>
#include <winrt/Microsoft.UI.Xaml.Media.Imaging.h>
#include <winrt/Microsoft.UI.Xaml.Markup.h>
#include <winrt/Microsoft.UI.Xaml.Automation.h>
#include <winrt/Microsoft.UI.Xaml.Automation.Provider.h>
#include <algorithm>
#include <optional>
#include <span>
#include <functional>
#include <fstream>
#include <set>
// The PCH contains projections and shared support only. Implementation
// headers belong to the source files that actually consume them.
#include "runtime/Microsoft.UI.Xaml/DependencyProperty/Property.h"
#include "runtime/lifetime/Lifetime.h"

namespace mux::runtime
{
    using Affine = D2D1::Matrix3x2F;
    template<class Args> bool handled(Args const& args)
    {
        if constexpr (requires { args.Handled(); }) return args.Handled();
        return false;
    }

    // Preserve the projected factory unless the implementation supplies a
    // post-composition step that needs the fully initialized outer identity.
    template<class T, class Base> auto select_factory(int) -> typename T::template Factory<Base>;
    template<class, class Base> auto select_factory(...) -> Base;
    template<class T, class Base> using factory_base = decltype(select_factory<T, Base>(0));
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

// Controls provider reference types without an implementation descriptor in WinUI.metadata.g.inl.
static constexpr ReferenceType controlsReferences[]
{
    { L"Attribute", L"Object" },
    { L"Boolean", {}, true },
    { L"Double", {}, true },
    { L"Int32", {}, true },
    { L"Microsoft.UI.Composition.CompositionColorSpace", L"Int32" },
    { L"Microsoft.UI.Composition.CompositionObject", L"Object" },
    { L"Microsoft.UI.Composition.CompositionPropertySet", L"Object" },
    { L"Microsoft.UI.Composition.SystemBackdrops.MicaKind", L"Int32" },
#ifdef MUX_PRERELEASE
    { L"Microsoft.UI.Xaml.Controls.FlowLayoutAnchorInfo", L"ValueType" },
#endif
    { L"Microsoft.UI.Xaml.Controls.IAnimatedVisual" },
    { L"Microsoft.UI.Xaml.Controls.IAnimatedVisual2" },
    { L"Microsoft.UI.Xaml.Controls.IAnimatedVisualSource" },
    { L"Microsoft.UI.Xaml.Controls.IAnimatedVisualSource2" },
    { L"Microsoft.UI.Xaml.Controls.IAnimatedVisualSource3" },
#ifdef MUX_PRERELEASE
    { L"Microsoft.UI.Xaml.Controls.IApplicationViewSpanningRects" },
#endif
    { L"Microsoft.UI.Xaml.Controls.IDynamicAnimatedVisualSource" },
    { L"Microsoft.UI.Xaml.Controls.IKeyIndexMapping" },
#ifdef MUX_PRERELEASE
    { L"Microsoft.UI.Xaml.Controls.ISelfPlayingAnimatedVisual" },
#endif
    { L"Microsoft.UI.Xaml.Controls.Primitives.IScrollController" },
    { L"Microsoft.UI.Xaml.Controls.Primitives.IScrollControllerPanningInfo" },
    { L"Microsoft.UI.Xaml.CornerRadius", {}, true },
    { L"Microsoft.UI.Xaml.CustomAttributes.MUXHasCustomActivationFactoryAttribute", L"Attribute", false, true },
    { L"Microsoft.UI.Xaml.CustomAttributes.MUXOverrideEnsurePropertiesAttribute", L"Attribute", false, true },
    { L"Microsoft.UI.Xaml.CustomAttributes.MUXPropertyChangedCallbackAttribute", L"Attribute", false, true },
    { L"Microsoft.UI.Xaml.CustomAttributes.MUXPropertyChangedCallbackMethodNameAttribute", L"Attribute", false, true },
    { L"Microsoft.UI.Xaml.CustomAttributes.MUXPropertyDefaultValueAttribute", L"Attribute", false, true },
    { L"Microsoft.UI.Xaml.CustomAttributes.MUXPropertyNeedsDependencyPropertyFieldAttribute", L"Attribute", false, true },
    { L"Microsoft.UI.Xaml.CustomAttributes.MUXPropertyTypeAttribute", L"Attribute", false, true },
    { L"Microsoft.UI.Xaml.CustomAttributes.MUXPropertyValidationCallbackAttribute", L"Attribute", false, true },
    { L"Microsoft.UI.Xaml.GridLength", {}, true },
    { L"Microsoft.UI.Xaml.IElementFactory", {}, true },
    { L"Microsoft.UI.Xaml.Input.ICommand", {}, true },
    { L"Microsoft.UI.Xaml.Thickness", {}, true },
    { L"Microsoft.Web.WebView2.Core.CoreWebView2", L"Object" },
    { L"Object", {}, true },
    { L"Single", {}, true },
    { L"String", {}, true },
    { L"TimeSpan", L"ValueType" },
    { L"Uri", L"Object" },
    { L"ValueType", L"Object" },
    { L"Windows.ApplicationModel.Contacts.Contact", L"Object" },
    { L"Windows.Devices.Geolocation.Geopoint", L"Object" },
#ifdef MUX_PRERELEASE
    { L"Windows.Foundation.Collections.IMap`2<String,Microsoft.UI.Xaml.DataTemplate>", L"Object" },
#endif
    { L"Windows.Foundation.Collections.IReadOnlyDictionary`2<String,Double>", L"Object" },
#ifdef MUX_PRERELEASE
    { L"Windows.Foundation.Collections.IReadOnlyList`1<Microsoft.UI.Xaml.Controls.IndexPath>", L"Object" },
#endif
    { L"Windows.Foundation.Collections.IReadOnlyList`1<Microsoft.UI.Xaml.UIElement>", L"Object" },
    { L"Windows.Foundation.Collections.IReadOnlyList`1<Object>", L"Object" },
    { L"Windows.Foundation.IReference`1<Boolean>" },
    { L"Windows.Foundation.IReference`1<Double>" },
    { L"Windows.Foundation.IReference`1<Windows.UI.Color>" },
    { L"Windows.Foundation.Numerics.Vector4", L"ValueType" },
    { L"Windows.Foundation.Point", L"ValueType" },
    { L"Windows.Foundation.Rect", L"ValueType" },
    { L"Windows.Globalization.NumberFormatting.INumberFormatter2", L"Object" },
    { L"Windows.UI.Color", L"ValueType" },
#ifdef MUX_PRERELEASE
    { L"Windows.UI.Core.CoreInputDeviceTypes", L"Int32" },
    { L"Windows.UI.Input.Inking.InkDrawingAttributes", L"Object" },
    { L"Windows.UI.Input.Inking.InkPresenterProtractor", L"Object" },
    { L"Windows.UI.Input.Inking.InkPresenterRuler", L"Object" },
#endif
};

static constexpr EnumValue controlsReferenceConstants[]
{
    { L"Microsoft.UI.Composition.CompositionColorSpace", L"Auto", static_cast<uint32_t>(winrt::Microsoft::UI::Composition::CompositionColorSpace::Auto), &box_enum<winrt::Microsoft::UI::Composition::CompositionColorSpace> },
    { L"Microsoft.UI.Composition.CompositionColorSpace", L"Hsl", static_cast<uint32_t>(winrt::Microsoft::UI::Composition::CompositionColorSpace::Hsl), &box_enum<winrt::Microsoft::UI::Composition::CompositionColorSpace> },
    { L"Microsoft.UI.Composition.CompositionColorSpace", L"Rgb", static_cast<uint32_t>(winrt::Microsoft::UI::Composition::CompositionColorSpace::Rgb), &box_enum<winrt::Microsoft::UI::Composition::CompositionColorSpace> },
    { L"Microsoft.UI.Composition.CompositionColorSpace", L"HslLinear", static_cast<uint32_t>(winrt::Microsoft::UI::Composition::CompositionColorSpace::HslLinear), &box_enum<winrt::Microsoft::UI::Composition::CompositionColorSpace> },
    { L"Microsoft.UI.Composition.CompositionColorSpace", L"RgbLinear", static_cast<uint32_t>(winrt::Microsoft::UI::Composition::CompositionColorSpace::RgbLinear), &box_enum<winrt::Microsoft::UI::Composition::CompositionColorSpace> },
    { L"Microsoft.UI.Composition.SystemBackdrops.MicaKind", L"Base", static_cast<uint32_t>(winrt::Microsoft::UI::Composition::SystemBackdrops::MicaKind::Base), &box_enum<winrt::Microsoft::UI::Composition::SystemBackdrops::MicaKind> },
    { L"Microsoft.UI.Composition.SystemBackdrops.MicaKind", L"BaseAlt", static_cast<uint32_t>(winrt::Microsoft::UI::Composition::SystemBackdrops::MicaKind::BaseAlt), &box_enum<winrt::Microsoft::UI::Composition::SystemBackdrops::MicaKind> },
    { L"Windows.UI.Core.CoreInputDeviceTypes", L"None", static_cast<uint32_t>(winrt::Windows::UI::Core::CoreInputDeviceTypes::None), &box_enum<winrt::Windows::UI::Core::CoreInputDeviceTypes> },
    { L"Windows.UI.Core.CoreInputDeviceTypes", L"Touch", static_cast<uint32_t>(winrt::Windows::UI::Core::CoreInputDeviceTypes::Touch), &box_enum<winrt::Windows::UI::Core::CoreInputDeviceTypes> },
    { L"Windows.UI.Core.CoreInputDeviceTypes", L"Pen", static_cast<uint32_t>(winrt::Windows::UI::Core::CoreInputDeviceTypes::Pen), &box_enum<winrt::Windows::UI::Core::CoreInputDeviceTypes> },
    { L"Windows.UI.Core.CoreInputDeviceTypes", L"Mouse", static_cast<uint32_t>(winrt::Windows::UI::Core::CoreInputDeviceTypes::Mouse), &box_enum<winrt::Windows::UI::Core::CoreInputDeviceTypes> },
};

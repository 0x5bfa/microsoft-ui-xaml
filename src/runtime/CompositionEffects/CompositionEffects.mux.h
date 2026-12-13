// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.Graphics.Effects.h>
#include <winrt/Microsoft.UI.Private.Composition.Effects.h>

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    // These graph nodes have no WinRT activation factories. Only the native
    // graph builders need constructors, and callers use the projected types.
    AlphaMaskEffect make_alpha_mask();
    ArithmeticCompositeEffect make_arithmetic_composite();
    BlendEffect make_blend();
    BorderEffect make_border();
    ColorMatrixEffect make_color_matrix();
    ColorSourceEffect make_color_source();
    CompositeStepEffect make_composite_step();
    ContrastEffect make_contrast();
    CrossFadeEffect make_cross_fade();
    DistantDiffuseEffect make_distant_diffuse();
    DistantSpecularEffect make_distant_specular();
    ExposureEffect make_exposure();
    GammaTransferEffect make_gamma_transfer();
    GaussianBlurEffect make_gaussian_blur();
    GrayscaleEffect make_grayscale();
    HueRotationEffect make_hue_rotation();
    InvertEffect make_invert();
    LinearTransferEffect make_linear_transfer();
    LuminanceToAlphaEffect make_luminance_to_alpha();
    OpacityEffect make_opacity();
    PointDiffuseEffect make_point_diffuse();
    PointSpecularEffect make_point_specular();
    PosterizeEffect make_posterize();
    PremultiplyEffect make_premultiply();
    SaturationEffect make_saturation();
    SepiaEffect make_sepia();
    SpotDiffuseEffect make_spot_diffuse();
    SpotSpecularEffect make_spot_specular();
    TemperatureAndTintEffect make_temperature_and_tint();
    TintEffect make_tint();
    Transform2DEffect make_transform_2d();
    UnPremultiplyEffect make_un_premultiply();
}

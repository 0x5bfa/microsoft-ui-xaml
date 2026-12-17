// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INTERPOLATION)
    Timeline::Object DoubleAnimation::sample(double, double progress, Object const& base)
    {
        return evaluate<double>(*this, progress, base);
    }
#else
#include "Media.Animation.DoubleAnimation.factory.g.inl"
#endif

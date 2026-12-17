// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
// Default-parameter samples from the original EasingFunctionBaseTests at normalized times.
        verify("BackEase", animation::BackEase{}, {
            { 0.0, 0.0, -1.1920928955078125E-07, 0.0 },
            { 0.5, -0.375, 1.375, 0.49999994039535522 },
            { 1.0, 1.0000001192092896, 1.0, 1.0 },
        });
        verify("BounceEase", animation::BounceEase{}, {
            { 0.00, 0.0, 0.0, 0.0 },
            { 0.25, 0.10937502980232239, 0.47265625, 0.23437498509883881 },
            { 0.50, 0.46874997019767761, 0.53125, 0.5 },
            { 0.75, 0.52734375, 0.890625, 0.765625 },
            { 1.00, 1.0, 1.0, 1.0 },
        });
        verify("CircleEase", animation::CircleEase{}, {
            { 0.0, 0.0, 0.0, 0.0 },
            { 0.5, 0.13397461175918579, 0.86602538824081421, 0.5 },
            { 1.0, 1.0, 1.0, 1.0 },
        });
        verify("CubicEase", animation::CubicEase{}, {
            { 0.0, 0.0, 0.0, 0.0 },
            { 1.0, 1.0, 1.0, 1.0 },
        });
        verify("ElasticEase", animation::ElasticEase{}, {
            { 0.00, 0.0, 0.0, 0.0 },
            { 0.50, -0.12899437546730042, 1.128994345664978, 0.5 },
            { 1.00, 1.0, 1.0, 1.0 },
        });
        verify("ExponentialEase", animation::ExponentialEase{}, {
            { 0.0, 0.0, 0.0, 0.0 },
            { 0.5, 0.26894143223762512, 0.73105859756469727, 0.5 },
            { 1.0, 1.0, 1.0, 1.0 },
        });
        verify("PowerEase", animation::PowerEase{}, {
            { 0.0, 0.0, 0.0, 0.0 },
            { 0.5, 0.25, 0.75, 0.5 },
            { 1.0, 1.0, 1.0, 1.0 },
        });
        verify("QuadraticEase", animation::QuadraticEase{}, {
            { 0.0, 0.0, 0.0, 0.0 },
            { 1.0, 1.0, 1.0, 1.0 },
        });
        verify("QuarticEase", animation::QuarticEase{}, {
            { 0.0, 0.0, 0.0, 0.0 },
            { 1.0, 1.0, 1.0, 1.0 },
        });
        verify("QuinticEase", animation::QuinticEase{}, {
            { 0.0, 0.0, 0.0, 0.0 },
            { 1.0, 1.0, 1.0, 1.0 },
        });
        verify("SineEase", animation::SineEase{}, {
            { 0.0, 0.0, 0.0, 0.0 },
            { 0.5, 0.29289323091506958, 0.70710676908493042, 0.5 },
            { 1.0, 1.0, 1.0, 1.0 },
        });

// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
// Group, source, destination, and expected transition indices from the archived
// VisualTransitionTableOptimizedLookupUnitTests. A negative index means no match.

run(L"visual-transition-empty", [&]
{
    verify({}, { { 0, 0, 1, -1 } });
});
run(L"visual-transition-default-group", [&]
{
    verify({ { 0, L"", L"" }, { 2, L"", L"" } },
        { { 0, 0, 1, 0 }, { 1, 0, 1, -1 }, { 2, 0, 1, 1 } });
});
run(L"visual-transition-to-only", [&]
{
    verify({ { 0, L"", L"State0" }, { 0, L"", L"State1" } },
        { { 0, 0, 1, 1 }, { 0, 1, 0, 0 }, { 1, 0, 2, -1 } });
});
run(L"visual-transition-from-only", [&]
{
    verify({ { 0, L"State0", L"" }, { 0, L"State1", L"" } },
        { { 0, 0, 1, 0 }, { 0, 1, 0, 1 }, { 1, 2, 1, -1 } });
});
run(L"visual-transition-both", [&]
{
    verify({ { 0, L"State0", L"State1" }, { 0, L"State0", L"State2" }, { 0, L"State1", L"State2" } },
        { { 0, 0, 1, 0 }, { 0, 0, 2, 1 }, { 0, 1, 2, 2 }, { 1, 2, 1, -1 } });
});
run(L"visual-transition-exclusion", [&]
{
    verify({ { 0, L"State0", L"State1" } }, { { 0, 0, 2, -1 } });
});
run(L"visual-transition-group-fallback", [&]
{
    verify({ { 0, L"State0", L"State1" }, { 0, L"", L"" } }, { { 0, 0, 2, 1 } });
});
run(L"visual-transition-scoring", [&]
{
    verify({ { 0, L"State0", L"" }, { 0, L"", L"State1" } }, { { 0, 0, 1, 1 } });
});

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INKPRESENTER_1)
    InkStrokeContainer::InkStrokeContainer(muxc::InkPresenter const& owner)
    {
        m_owner = owner;
    }

    void InkStrokeContainer::Clear()
    {
        // Fire-and-forget: clearing does not need a result on the UI thread.
        RunOnInkHostThread(m_owner,
            [](inking::InkPresenter const& presenter)
            {
                RequireStrokeContainer(presenter).Clear();
            });
    }

    winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> InkStrokeContainer::GetStrokes()
    {
        // InkStroke is agile, so the strokes enumerated on the ink thread can be handed back
        // to the UI thread. RunOnInkHostThreadSync blocks until the ink thread has populated
        // the snapshot, so capturing it by reference is safe.
        std::vector<inking::InkStroke> snapshot;

        RunOnInkHostThreadSync(m_owner,
            [&snapshot](inking::InkPresenter const& presenter)
            {
                for (auto const& stroke : RequireStrokeContainer(presenter).GetStrokes())
                {
                    snapshot.push_back(stroke);
                }
            },
            /* pumpMessages */ false);

        return winrt::single_threaded_vector<inking::InkStroke>(std::move(snapshot)).GetView();
    }

    void InkStrokeContainer::AddStroke(inking::InkStroke const& stroke)
    {
        // InkStroke is agile, so it can be captured into the ink-thread work item.
        RunOnInkHostThread(m_owner,
            [stroke](inking::InkPresenter const& presenter)
            {
                RequireStrokeContainer(presenter).AddStroke(stroke);
            });
    }

    void InkStrokeContainer::AddStrokes(winrt::Windows::Foundation::Collections::IIterable<inking::InkStroke> const& strokes)
    {
        // InkStroke is agile; build an agile vector on the UI thread (single_threaded_vector is
        // agile and copyable, so it can be captured into the fire-and-forget work item; the
        // incoming IIterable itself may not be agile).
        auto agileStrokes = winrt::single_threaded_vector<inking::InkStroke>();
        if (strokes)
        {
            for (auto const& stroke : strokes) { agileStrokes.Append(stroke); }
        }

        RunOnInkHostThread(m_owner,
            [agileStrokes](inking::InkPresenter const& presenter)
            {
                RequireStrokeContainer(presenter).AddStrokes(agileStrokes);
            });
    }

    winrt::Windows::Foundation::IAsyncAction InkStrokeContainer::SaveAsync(winrt::Windows::Storage::Streams::IOutputStream outputStream)
    {
        auto lifetime = get_strong();

        // Move off the UI thread so the synchronous ink-thread wait never blocks it.
        co_await winrt::resume_background();

        RunOnInkHostThreadSync(m_owner,
            [outputStream](inking::InkPresenter const& presenter)
            {
                // Run the OS async to completion on the ink thread that owns the container.
                RequireStrokeContainer(presenter).SaveAsync(outputStream).get();
            },
            /* pumpMessages */ false);
    }

    winrt::Windows::Foundation::IAsyncAction InkStrokeContainer::SaveAsync(winrt::Windows::Storage::Streams::IOutputStream outputStream, inking::InkPersistenceFormat inkPersistenceFormat)
    {
        auto lifetime = get_strong();

        // Move off the UI thread so the synchronous ink-thread wait never blocks it.
        co_await winrt::resume_background();

        RunOnInkHostThreadSync(m_owner,
            [outputStream, inkPersistenceFormat](inking::InkPresenter const& presenter)
            {
                // Run the OS async to completion on the ink thread that owns the container.
                RequireStrokeContainer(presenter).SaveAsync(outputStream, inkPersistenceFormat).get();
            },
            /* pumpMessages */ false);
    }

    winrt::Windows::Foundation::IAsyncAction InkStrokeContainer::LoadAsync(winrt::Windows::Storage::Streams::IInputStream inputStream)
    {
        auto lifetime = get_strong();

        co_await winrt::resume_background();

        RunOnInkHostThreadSync(m_owner,
            [inputStream](inking::InkPresenter const& presenter)
            {
                RequireStrokeContainer(presenter).LoadAsync(inputStream).get();
            },
            /* pumpMessages */ false);
    }
#elif defined(WINUI_XAML_INKPRESENTER_2)
    inking::InkStroke InkStrokeContainer::GetStrokeById(uint32_t id)
    {
        inking::InkStroke result{ nullptr };
        RunOnInkHostThreadSync(m_owner,
            [&result, id](inking::InkPresenter const& presenter)
            {
                result = RequireStrokeContainer(presenter).GetStrokeById(id);
            },
            /* pumpMessages */ false);
        return result;
    }

    winrt::Windows::Foundation::Rect InkStrokeContainer::DeleteSelected()
    {
        winrt::Windows::Foundation::Rect result{};
        RunOnInkHostThreadSync(m_owner,
            [&result](inking::InkPresenter const& presenter)
            {
                result = RequireStrokeContainer(presenter).DeleteSelected();
            },
            /* pumpMessages */ false);
        return result;
    }

    winrt::Windows::Foundation::Rect InkStrokeContainer::MoveSelected(winrt::Windows::Foundation::Point const& translation)
    {
        winrt::Windows::Foundation::Rect result{};
        RunOnInkHostThreadSync(m_owner,
            [&result, translation](inking::InkPresenter const& presenter)
            {
                result = RequireStrokeContainer(presenter).MoveSelected(translation);
            },
            /* pumpMessages */ false);
        return result;
    }

    winrt::Windows::Foundation::Rect InkStrokeContainer::SelectWithLine(winrt::Windows::Foundation::Point const& from, winrt::Windows::Foundation::Point const& to)
    {
        winrt::Windows::Foundation::Rect result{};
        RunOnInkHostThreadSync(m_owner,
            [&result, from, to](inking::InkPresenter const& presenter)
            {
                result = RequireStrokeContainer(presenter).SelectWithLine(from, to);
            },
            /* pumpMessages */ false);
        return result;
    }

    winrt::Windows::Foundation::Rect InkStrokeContainer::SelectWithPolyLine(winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::Point> const& points)
    {
        // Point is an agile value type; snapshot on the UI thread and rebuild an agile vector on
        // the ink thread (the IIterable itself may not be agile).
        std::vector<winrt::Windows::Foundation::Point> snapshot;
        if (points)
        {
            for (auto const& p : points) { snapshot.push_back(p); }
        }

        winrt::Windows::Foundation::Rect result{};
        RunOnInkHostThreadSync(m_owner,
            [&result, &snapshot](inking::InkPresenter const& presenter)
            {
                auto vec = winrt::single_threaded_vector<winrt::Windows::Foundation::Point>();
                for (auto const& p : snapshot) { vec.Append(p); }
                result = RequireStrokeContainer(presenter).SelectWithPolyLine(vec);
            },
            /* pumpMessages */ false);
        return result;
    }

    winrt::Windows::Foundation::Rect InkStrokeContainer::BoundingRect()
    {
        // Value-type Rect crosses the thread boundary safely; block for the result.
        winrt::Windows::Foundation::Rect result{};
        RunOnInkHostThreadSync(m_owner,
            [&result](inking::InkPresenter const& presenter)
            {
                result = RequireStrokeContainer(presenter).BoundingRect();
            },
            /* pumpMessages */ false);
        return result;
    }
#elif defined(WINUI_XAML_INKPRESENTER_3)
    void InkStrokeContainer::CopySelectedToClipboard()
    {
        RunOnInkHostThreadSync(m_owner,
            [](inking::InkPresenter const& presenter)
            {
                RequireStrokeContainer(presenter).CopySelectedToClipboard();
            },
            /* pumpMessages */ true);
    }

    winrt::Windows::Foundation::Rect InkStrokeContainer::PasteFromClipboard(winrt::Windows::Foundation::Point const& position)
    {
        winrt::Windows::Foundation::Rect result{};
        RunOnInkHostThreadSync(m_owner,
            [&result, position](inking::InkPresenter const& presenter)
            {
                result = RequireStrokeContainer(presenter).PasteFromClipboard(position);
            },
            /* pumpMessages */ true);
        return result;
    }

    bool InkStrokeContainer::CanPasteFromClipboard()
    {
        bool result = false;
        RunOnInkHostThreadSync(m_owner,
            [&result](inking::InkPresenter const& presenter)
            {
                result = RequireStrokeContainer(presenter).CanPasteFromClipboard();
            },
            /* pumpMessages */ true);
        return result;
    }
#else
#include "Controls.InkStrokeContainer.factory.g.inl"
#endif

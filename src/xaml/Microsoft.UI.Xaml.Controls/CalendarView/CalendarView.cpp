// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_CALENDARSELECTION)
    CalendarView::CalendarView()
    {
        initialize(SelectedDatesDescriptor, make<SelectedDatesVector>(get_weak()));
        initialize(TemplateSettingsDescriptor, make<Primitives::implementation::CalendarViewTemplateSettings>());
    }

    bool CalendarView::same_day(Date left, Date right)
    {
        if (left == right) return true;
        auto value = picking::calendar(L"GregorianCalendar");
        return day_key(value, left) == day_key(value, right);
    }

    CalendarView::Day CalendarView::day_item(Date date)
    {
        if (DisplayMode() == Mode::Month)
            for (auto const& cell : cells)
                if (same_day(cell.date, date)) return cell.control.get().try_as<Day>();
        return nullptr;
    }

    bool CalendarView::selected(Date date)
    {
        uint32_t index{};
        return SelectedDates().IndexOf(date, index);
    }

    void CalendarView::validate_selection(Dates const& dates)
    {
        auto mode = SelectionMode();
        if (mode == CalendarViewSelectionMode::None || (mode == CalendarViewSelectionMode::Single && dates.size() > 1))
            throw hresult_error(E_FAIL, L"The current selection mode does not allow more dates.");
        for (auto date : dates)
            if (auto item = day_item(date); item && item.IsBlackout())
                throw hresult_error(E_FAIL, L"A blackout date cannot be selected.");
    }

    void CalendarView::blackout(Date date)
    {
        auto selection = SelectedDates();
        if (!selection.Size()) return;
        Dates next;
        for (auto value : selection) if (!same_day(value, date)) next.push_back(value);
        if (next.size() != selection.Size()) selection.ReplaceAll(next);
    }

    void CalendarView::selection_changed(Dates const& before, Dates const& after)
    {
        auto value = picking::calendar(L"GregorianCalendar");
        std::map<int, Date> prior, current;
        for (auto date : before) prior.try_emplace(day_key(value, date), date);
        for (auto date : after) current.try_emplace(day_key(value, date), date);
        Dates added, removed;
        for (auto [day, date] : current) if (!prior.contains(day)) added.push_back(date);
        for (auto [day, date] : prior) if (!current.contains(day)) removed.push_back(date);
        if (added.empty() && removed.empty()) return;
        refresh_items();
        auto args = make<CalendarViewSelectedDatesChangedEventArgs>(added, removed);
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::CalendarView, Controls::CalendarViewSelectedDatesChangedEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.CalendarView.SelectedDatesChanged", self().as<Controls::CalendarView>(), args);
        selection_automation(added, removed);
    }

    void CalendarView::activate(Date date, Xaml::FocusState focus)
    {
        if (!IsEnabled()) return;
        Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Invoke, self());
        if (DisplayMode() != Mode::Month)
        {
            auto previous = picking::calendar(CalendarIdentifier());
            previous.SetDateTime(display);
            auto target = picking::calendar(CalendarIdentifier());
            target.SetDateTime(date);
            if (DisplayMode() == Mode::Decade)
            {
                int month = previous.Month();
                if (target.FirstMonthInThisYear() <= target.LastMonthInThisYear())
                    month = std::clamp(month, target.FirstMonthInThisYear(), target.LastMonthInThisYear());
                target.Month(month);
            }
            target.Day(std::clamp(previous.Day(), target.FirstDayInThisMonth(), target.LastDayInThisMonth()));
            display = target.GetDateTime();
            zoom(-1);
            if (focus == Xaml::FocusState::Keyboard) focus_date(display);
            return;
        }
        if (SelectionMode() == CalendarViewSelectionMode::None) return;
        if (auto item = day_item(date); item && item.IsBlackout()) return;
        display = date;
        if (selected(date)) blackout(date);
        else if (SelectionMode() == CalendarViewSelectionMode::Single) SelectedDates().ReplaceAll({ date });
        else SelectedDates().Append(date);
    }
#elif defined(WINUI_XAML_FROM_CALENDARVIEWPEERS_1)
    CalendarView::Peer CalendarView::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::CalendarViewAutomationPeer>(self().as<Controls::CalendarView>()).as<Peer>();
    }
#elif defined(WINUI_XAML_FROM_CALENDARVIEWPEERS_2)
    void CalendarView::install_item_peer(Xaml::FrameworkElement const& element, bool header)
    {
        using namespace Automation::Peers::implementation;
        if (header)
            node(element).peer.set(make_self<FrameworkElementAutomationPeer>(element).as<Peer>());
        else
            node(element).peer.set(make_self<CalendarViewItemAutomationPeer>(element, self().as<Controls::CalendarView>()).as<Peer>());
    }

    CalendarView::Peer CalendarView::row_header(Date date)
    {
        if (DisplayMode() == Mode::Decade) return nullptr;
        auto name = formatted(date, DisplayMode() == Mode::Month ? L"month.full year" : L"year");
        // The same month/year should have one provider even across adjacent rows.
        if (auto current = currentHeader.get(); current && current.GetName() == name) return current;
        if (auto previous = previousHeader.get(); previous && previous.GetName() == name) return previous;
        auto header = make_self<Automation::Peers::implementation::CalendarViewHeaderAutomationPeer>(
            self().as<Controls::CalendarView>(), name).as<Peer>();
        previousHeader.set(currentHeader.get());
        currentHeader.set(header);
        return header;
    }

    void CalendarView::install_scroll_peer(Controls::ScrollViewer const& viewer)
    {
        node(viewer).peer.set(make_self<Automation::Peers::implementation::CalendarScrollViewerAutomationPeer>(
            viewer, self().as<Controls::CalendarView>()).as<Peer>());
    }

    void CalendarView::selection_automation(Dates const& added, Dates const& removed)
    {
        using Event = Automation::Peers::AutomationEvents;
        using PeerFactory = Automation::Peers::FrameworkElementAutomationPeer;
        if (!peer.get() && !Peer::ListenerExists(Event::SelectionPatternOnInvalidated) &&
            !Peer::ListenerExists(Event::SelectionItemPatternOnElementSelected) &&
            !Peer::ListenerExists(Event::SelectionItemPatternOnElementAddedToSelection) &&
            !Peer::ListenerExists(Event::SelectionItemPatternOnElementRemovedFromSelection)) return;
        bool single = added.size() == 1 && SelectedDates().Size() == 1;
        if (!single && added.size() + removed.size() > 20)
        {
            PeerFactory::CreatePeerForElement(self()).RaiseAutomationEvent(Event::SelectionPatternOnInvalidated);
            return;
        }
        for (auto date : added)
            if (auto item = day_item(date)) PeerFactory::CreatePeerForElement(item).RaiseAutomationEvent(single ?
                Event::SelectionItemPatternOnElementSelected : Event::SelectionItemPatternOnElementAddedToSelection);
        for (auto date : removed)
            if (auto item = day_item(date))
                PeerFactory::CreatePeerForElement(item).RaiseAutomationEvent(Event::SelectionItemPatternOnElementRemovedFromSelection);
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/CalendarView/CalendarView.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/CalendarPanel/CalendarPanel.h"
#include "xaml/Microsoft.UI.Xaml.Controls/CalendarView/CalendarViewDayItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/CalendarView/CalendarViewDayItemChangingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/PickerCalendar.h"
#include "Controls.Primitives.CalendarViewTemplateSettings.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Settings = Primitives::implementation::CalendarViewTemplateSettings;
        using Mode = Controls::CalendarViewDisplayMode;
        using Date = picking::Date;
        constexpr std::array buttonsNames{ L"HeaderButton", L"PreviousButton", L"NextButton" };
        constexpr std::array panelNames{ L"MonthViewPanel", L"YearViewPanel", L"DecadeViewPanel" };
        constexpr std::array scrollNames{ L"MonthViewScrollViewer", L"YearViewScrollViewer", L"DecadeViewScrollViewer" };
        constexpr std::array modeNames{ L"Month", L"Year", L"Decade" };
        constexpr std::array weekProperties{ &Settings::WeekDay1Descriptor, &Settings::WeekDay2Descriptor,
            &Settings::WeekDay3Descriptor, &Settings::WeekDay4Descriptor, &Settings::WeekDay5Descriptor,
            &Settings::WeekDay6Descriptor, &Settings::WeekDay7Descriptor };

        Date step(picking::Calendar const& value, Date date, Mode mode, int count, Date low, Date high)
        {
            value.SetDateTime(date);
            try
            {
                if (mode == Mode::Month) value.AddDays(count);
                else if (mode == Mode::Year) value.AddMonths(count);
                else value.AddYears(count);
                return std::clamp(value.GetDateTime(), low, high);
            }
            catch (hresult_error const&)
            {
                // Calendar arithmetic can cross the first/last supported era.
                return count < 0 ? low : high;
            }
        }

        bool same_entry(picking::Calendar const& value, Date a, Date b, Mode mode)
        {
            value.SetDateTime(a);
            int era = value.Era(), year = value.Year(), month = value.Month(), day = value.Day();
            value.SetDateTime(b);
            return era == value.Era() && year == value.Year() &&
                (mode == Mode::Decade || (month == value.Month() && (mode == Mode::Year || day == value.Day())));
        }

        // Search with Calendar arithmetic. Dividing elapsed ticks by a day
        // would place the first row incorrectly across daylight saving changes.
        int distance(picking::Calendar const& calendar, Date first, Date last, Mode mode)
        {
            if (last <= first || same_entry(calendar, first, last, mode)) return 0;
            int low = 0, high = 1;
            auto before = [&](int count)
            {
                auto current = step(calendar, first, mode, count, first, last);
                return current < last && !same_entry(calendar, current, last, mode);
            };
            while (before(high)) high *= 2;
            while (high - low > 1)
            {
                int middle = low + (high - low) / 2;
                if (before(middle)) low = middle;
                else high = middle;
            }
            return high;
        }
    }

    CalendarView::Date CalendarView::DefaultMinDate() { return picking::default_limits().first; }
    CalendarView::Date CalendarView::DefaultMaxDate() { return picking::default_limits().second; }

    hstring CalendarView::formatted(Date date, hstring const& pattern)
    {
        return picking::formatter(pattern, CalendarIdentifier(), Language()).Format(date);
    }

    void CalendarView::SetDisplayDate(Date const& date)
    {
        tracking.check_thread();
        if (generating && date == display) return;
        display = date;
        scrollRow.reset();
        rebuild();
    }

    void CalendarView::SetYearDecadeDisplayDimensions(int32_t count, int32_t lines)
    {
        tracking.check_thread();
        if (count <= 0 || lines <= 0 || count > INT32_MAX / lines) throw hresult_invalid_argument();
        yearColumns = count;
        yearRows = lines;
        if (DisplayMode() != Mode::Month) rebuild();
    }

    void CalendarView::prepare()
    {
        Control::prepare();
        if (!applied) return;
        picking::Calendar now;
        auto zone = now.GetTimeZone();
        auto date = winrt::clock::now();
        if (timeZone != zone || !same_day(today, date))
        {
            timeZone = zone;
            today = date;
            rebuild();
        }
    }

    CalendarView::Visual CalendarView::default_content()
    {
        Controls::StackPanel root, bar;
        get_self<Xaml::implementation::FrameworkElement>(root.as<Element>())->scopeRoot = true;
        bar.Orientation(Controls::Orientation::Horizontal);
        for (int i = 0; i < 3; ++i)
        {
            Controls::Button part;
            part.Name(buttonsNames[i]);
            part.MinWidth(i ? 40 : 200);
            if (i) part.Content(box_value(hstring(i == 1 ? L"\x2039" : L"\x203a")));
            bar.Children().Append(part);
        }
        root.Children().Append(bar);
        PanelType names;
        names.Name(L"WeekDayNames");
        get_self<Primitives::implementation::CalendarPanel>(names)->dimensions(7, 1, 0, 28);
        for (int i = 0; i < 7; ++i)
        {
            Controls::TextBlock part;
            part.Name(L"WeekDay" + to_hstring(i + 1));
            part.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
            part.VerticalAlignment(Xaml::VerticalAlignment::Center);
            names.Children().Append(part);
        }
        root.Children().Append(names);
        for (int i = 0; i < 3; ++i)
        {
            PanelType panel;
            panel.Name(panelNames[i]);
            Controls::ScrollViewer viewer;
            viewer.Name(scrollNames[i]);
            viewer.Content(panel);
            viewer.HorizontalScrollMode(Controls::ScrollMode::Disabled);
            viewer.VerticalScrollBarVisibility(Controls::ScrollBarVisibility::Hidden);
            root.Children().Append(viewer);
        }
        return root;
    }

    void CalendarView::OnApplyTemplate()
    {
        for (int i = 0; i < 3; ++i)
        {
            auto panel = GetTemplateChild(panelNames[i]).try_as<PanelType>();
            if (auto scroll = GetTemplateChild(scrollNames[i]).try_as<Controls::ScrollViewer>())
            {
                if (!panel) panel = scroll.Content().try_as<PanelType>();
                viewers[i] = scroll;
                install_scroll_peer(scroll);
                scrollTokens[i] = scroll.ViewChanged([weak = get_weak()](Object const& sender, auto const&)
                {
                    if (auto owner = weak.get()) owner->scroll_rows(sender.as<Controls::ScrollViewer>());
                });
            }
            panels[i] = panel;
            auto part = GetTemplateChild(buttonsNames[i]).try_as<Controls::Button>();
            buttons[i] = part;
            if (part)
            {
                clicks[i] = part.Click([weak = get_weak(), i](auto const&, auto const&)
                {
                    if (auto view = weak.get())
                    {
                        if (!i) view->zoom(1);
                        else view->change_scope(i == 1 ? -1 : 1);
                    }
                });
            }
        }
        week = GetTemplateChild(L"WeekDayNames").try_as<PanelType>();
        for (int i = 0; i < 7; ++i)
        {
            auto label = GetTemplateChild(L"WeekDay" + to_hstring(i + 1)).try_as<Controls::TextBlock>();
            weekdays[i] = label;
            if (label) install_item_peer(label, true);
        }
        timeZone = picking::Calendar{}.GetTimeZone();
        rebuild();
    }

    void CalendarView::replacing(Property const& key, Object const& old, Object const& next)
    {
        Control::replacing(key, old, next);
        if (&key == &NumberOfWeeksInViewDescriptor)
        {
            auto count = unbox_value<int32_t>(next);
            if (count < 2 || count > 8) throw hresult_error(E_FAIL, L"NumberOfWeeksInView must be between 2 and 8.");
        }
        if (&key == &CalendarIdentifierDescriptor) picking::calendar(unbox_value<hstring>(next));
        if (&key == &DayOfWeekFormatDescriptor)
        {
            auto pattern = unbox_value<hstring>(next);
            if (!pattern.empty()) picking::formatter(pattern, CalendarIdentifier(), Language());
        }
        if (&key == &DisplayModeDescriptor && uint32_t(unbox_value<Mode>(next)) > 2) throw hresult_invalid_argument();
        if (&key == &FirstDayOfWeekDescriptor && uint32_t(unbox_value<winrt::Windows::Globalization::DayOfWeek>(next)) > 6)
            throw hresult_invalid_argument();
    }

    void CalendarView::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            for (int i = 0; i < 3; ++i)
            {
                if (auto part = buttons[i].get()) part.Click(clicks[i]);
                if (auto scroll = viewers[i].get()) scroll.ViewChanged(scrollTokens[i]);
            }
            viewers = {};
            recycle();
            process_phases();
        }
        Control::replaced(key, old, next);
        if (&key == &SelectionModeDescriptor)
        {
            auto dates = SelectedDates();
            if (SelectionMode() == CalendarViewSelectionMode::None) dates.Clear();
            else if (SelectionMode() == CalendarViewSelectionMode::Single && dates.Size() > 1)
                dates.ReplaceAll({ dates.GetAt(0) });
        }
        if (!applied) return;
        if (&key == &DisplayModeDescriptor || &key == &CalendarIdentifierDescriptor || &key == &LanguageDescriptor ||
            &key == &MinDateDescriptor || &key == &MaxDateDescriptor || &key == &FirstDayOfWeekDescriptor ||
            &key == &NumberOfWeeksInViewDescriptor || &key == &DayOfWeekFormatDescriptor || &key == &IsGroupLabelVisibleDescriptor ||
            &key == &CalendarViewDayItemStyleDescriptor || &key == &FlowDirectionDescriptor) rebuild();
        else if (key.owner == L"Microsoft.UI.Xaml.Controls.CalendarView" || &key == &IsEnabledDescriptor)
        {
            refresh_items();
            update_state(true);
        }
    }

    void CalendarView::update_state(bool transitions)
    {
        auto control = self().as<Controls::Control>();
        Xaml::VisualStateManager::GoToState(control, modeNames[int(DisplayMode())], transitions);
        Xaml::VisualStateManager::GoToState(control, IsEnabled() ? L"Normal" : L"Disabled", transitions);
    }

    CalendarView::Size CalendarView::ArrangeOverride(Size const& finalSize)
    {
        adjusting = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ adjusting };
        auto size = Control::ArrangeOverride(finalSize);
        if (alignToRow)
        {
            if (auto scroll = viewers[int(DisplayMode())].get(); scroll && scroll.ViewportHeight() > 0)
            {
                alignToRow = false;
                if (scroll.ChangeView(nullptr, double(topRow) * rowHeight, nullptr, true))
                    size = Control::ArrangeOverride(finalSize);
            }
        }
        auto settings = TemplateSettings();
        auto target = get_self<Settings>(settings);
        Rect clip{ 0, 0, finalSize.Width, finalSize.Height };
        if (auto scroll = viewers[int(DisplayMode())].get())
            clip = { 0, 0, float(scroll.ViewportWidth()), float(scroll.ViewportHeight()) };
        else if (auto panel = panels[int(DisplayMode())].get())
            clip = { 0, 0, float(panel.ActualWidth()), float(panel.ActualHeight()) };
        target->update(Settings::CenterXDescriptor, Source::Local, box_value(clip.Width / 2.0));
        target->update(Settings::CenterYDescriptor, Source::Local, box_value(clip.Height / 2.0));
        target->update(Settings::ClipRectDescriptor, Source::Local, box_value(clip));
        return size;
    }

    void CalendarView::update_weekdays()
    {
        auto active = DisplayMode() == Mode::Month ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed;
        if (auto names = week.get()) names.Visibility(active);
        auto settings = TemplateSettings();
        auto value = picking::calendar(CalendarIdentifier());
        value.SetToNow();
        value.AddDays(int(FirstDayOfWeek()) - int(value.DayOfWeek()));
        auto pattern = DayOfWeekFormat();
        auto custom = picking::formatter(pattern.empty() ? hstring(L"dayofweek") : pattern, CalendarIdentifier(), Language());
        auto full = picking::formatter(L"dayofweek.full", CalendarIdentifier(), Language());
        for (int i = 0; i < 7; ++i)
        {
            auto name = pattern.empty() ? value.DayOfWeekAsString(1) : custom.Format(value.GetDateTime());
            get_self<Settings>(settings)->update(*weekProperties[i], Source::Local, box_value(name));
            if (auto label = weekdays[i].get())
            {
                label.Text(name);
                label.Visibility(active);
                Automation::AutomationProperties::SetName(label, full.Format(value.GetDateTime()));
            }
            value.AddDays(1);
        }
    }

    void CalendarView::rebuild()
    {
        if (!applied) return;
        if (generating) { again = true; return; }
        generating = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ generating };
        do
        {
            again = false;
            populate();
        }
        while (again && applied);
        InvalidateMeasure();
    }

    void CalendarView::populate()
    {
        auto mode = DisplayMode();
        auto value = picking::calendar(CalendarIdentifier());
        auto [low, high] = picking::supported_range(value, MinDate(), MaxDate());
        auto requested = std::exchange(scrollRow, std::nullopt);
        auto settings = TemplateSettings();
        auto target = get_self<Settings>(settings);
        auto selfView = self().as<Controls::CalendarView>();
        columns = mode == Mode::Month ? 7 : yearColumns;
        rows = mode == Mode::Month ? NumberOfWeeksInView() : yearRows;
        for (int i = 0; i < 3; ++i)
        {
            auto visibility = i == int(mode) ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed;
            if (auto panel = panels[i].get()) panel.Visibility(visibility);
            if (auto scroll = viewers[i].get()) scroll.Visibility(visibility);
        }
        update_weekdays();
        auto panel = panels[int(mode)].get();
        if (low > high || !panel)
        {
            recycle();
            process_phases();
            for (auto& button : buttons) if (auto part = button.get()) part.IsEnabled(false);
            target->update(Settings::HeaderTextDescriptor, Source::Local, box_value(hstring{}));
            return;
        }
        display = std::clamp(display, low, high);
        value.SetDateTime(display);
        hstring header;
        int leading = 0;
        int ordinal = 0;
        if (mode == Mode::Month)
        {
            header = formatted(display, L"month.full year");
            ordinal = value.Day() - value.FirstDayInThisMonth();
            value.Day(value.FirstDayInThisMonth());
            firstScope = value.GetDateTime();
            leading = (int(value.DayOfWeek()) - int(FirstDayOfWeek()) + 7) % 7;
            value.Day(value.LastDayInThisMonth());
            lastScope = value.GetDateTime();
        }
        else if (mode == Mode::Year)
        {
            header = formatted(display, L"year");
            int month = value.Month();
            firstScope = picking::year_edge(value, display, false);
            while (value.Month() != month && ordinal + 1 < value.NumberOfMonthsInThisYear())
            {
                value.AddMonths(1);
                ++ordinal;
            }
            lastScope = picking::year_edge(value, display, true);
        }
        else
        {
            ordinal = value.Year() % 10;
            int start = std::max(value.FirstYearInThisEra(), value.Year() - ordinal);
            int end = std::min(value.LastYearInThisEra(), value.Year() - ordinal + 9);
            ordinal = value.Year() - start;
            firstScope = picking::year_edge(value, display, false);
            value.Year(start);
            firstScope = value.GetDateTime();
            value.Year(end);
            lastScope = picking::year_edge(value, value.GetDateTime(), true);
            header = formatted(firstScope, L"year") + L" – " + formatted(lastScope, L"year");
        }
        int capacity = columns * rows;
        int page = (ordinal + leading) / capacity;
        int offset = page * capacity - leading;
        Date start = step(value, std::clamp(firstScope, low, high), mode, offset, low, high);
        int slot = 0;
        topRow = totalRows = leadingDays = 0;
        rowHeight = mode == Mode::Month ? 40.f : 56.f;
        if (auto scroll = viewers[int(mode)].get())
        {
            value.SetDateTime(low);
            if (mode == Mode::Month) leadingDays = (int(value.DayOfWeek()) - int(FirstDayOfWeek()) + 7) % 7;
            totalRows = 1 + (distance(value, low, high, mode) + leadingDays) / columns;
            int targetRow = requested ? *requested : (distance(value, low, start, mode) + leadingDays) / columns;
            topRow = std::clamp(targetRow, 0, std::max(0, totalRows - rows));
            int position = topRow * columns - leadingDays;
            slot = std::max(0, -position);
            start = step(value, low, mode, std::max(0, position), low, high);
            scroll.Height(double(rows) * rowHeight);
            alignToRow = !requested;
            // Include a partially visible trailing row during movement.
            if (requested && scroll.VerticalOffset() > topRow * rowHeight && capacity <= INT32_MAX - columns)
                capacity += columns;
        }
        else if (mode == Mode::Month)
        {
            value.SetDateTime(start);
            slot = (int(value.DayOfWeek()) - int(FirstDayOfWeek()) + 7) % 7;
        }
        // Scrolling by one row must not restart every callback or move focus
        // away from a day that remains inside the viewport.
        RetainedDays retained;
        if (requested && mode == Mode::Month)
        {
            auto visible = start;
            for (int index = slot; index < capacity; ++index)
            {
                auto found = std::find_if(cells.begin(), cells.end(), [&](Cell const& cell) { return cell.date == visible; });
                if (found != cells.end())
                    if (auto day = found->control.get().try_as<Day>()) retained.emplace(visible, day);
                if (same_entry(value, visible, high, mode)) break;
                visible = step(value, visible, mode, 1, low, high);
            }
        }
        auto recycled = recycle(retained);
        get_self<Primitives::implementation::CalendarPanel>(panel)->dimensions(columns, rows, slot, rowHeight, topRow, totalRows);
        auto itemFormat = picking::formatter(mode == Mode::Month ? L"day" : mode == Mode::Year ?
            L"month.abbreviated" : L"year", CalendarIdentifier(), Language());
        auto groupFormat = picking::formatter(mode == Mode::Month ? L"month.abbreviated" : L"year", CalendarIdentifier(), Language());
        auto accessible = picking::formatter(mode == Mode::Month ? L"day month.full year" :
            mode == Mode::Year ? L"month.full year" : L"year", CalendarIdentifier(), Language());
        Date date = start;
        auto children = panel.Children();
        auto now = std::clamp(today, low, high);
        for (; slot < capacity; ++slot)
        {
            value.SetDateTime(date);
            bool groupStart = mode == Mode::Month ? value.Day() == value.FirstDayInThisMonth() :
                mode == Mode::Year ? value.Month() == value.FirstMonthInThisYear() : value.Year() % 10 == 0;
            auto group = IsGroupLabelVisible() && groupStart ? groupFormat.Format(date) : hstring{};
            auto text = itemFormat.Format(date);
            Controls::Control control{ nullptr };
            auto existing = retained.find(date);
            if (existing != retained.end()) control = existing->second;
            else if (mode == Mode::Month)
            {
                Day item{ nullptr };
                if (!recycled.empty())
                {
                    item = recycled.back();
                    recycled.pop_back();
                    item.IsBlackout(false);
                    item.SetDensityColors(nullptr);
                }
                else item = Day{};
                item.Style(CalendarViewDayItemStyle());
                get_self<CalendarViewDayItem>(item)->prepare_day(selfView, date, text, group);
                control = item;
            }
            else
            {
                Controls::Button item;
                Controls::StackPanel face;
                Controls::TextBlock title, subtitle;
                title.Text(text);
                title.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
                subtitle.Text(group);
                subtitle.Visibility(group.empty() ? Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
                face.Children().Append(subtitle);
                face.Children().Append(title);
                item.Content(face);
                item.Click([weak = get_weak(), date](auto const&, auto const&)
                {
                    if (auto owner = weak.get()) owner->activate(date, Xaml::FocusState::Keyboard);
                });
                item.GotFocus([weak = get_weak(), date](auto const&, auto const&)
                {
                    if (auto owner = weak.get()) owner->on_focus(date);
                });
                control = item;
                install_item_peer(item, false);
            }
            bool isToday = now == today && same_entry(value, now, date, mode);
            bool outside = (date < firstScope && !same_entry(value, date, firstScope, mode)) ||
                (date > lastScope && !same_entry(value, date, lastScope, mode));
            control.IsTabStop(same_entry(value, date, display, mode));
            Automation::AutomationProperties::SetName(control, accessible.Format(date));
            cells.push_back({ date, make_weak(control), slot, isToday, outside });
            if (existing == retained.end())
            {
                children.InsertAt(uint32_t(cells.size() - 1), control);
                if (mode == Mode::Month) changing(control.as<Day>(), false);
            }
            if (again || !applied || same_entry(value, date, high, mode)) break;
            auto next = step(value, date, mode, 1, low, high);
            if (next <= date || same_entry(value, date, next, mode)) break;
            date = next;
        }
        if (again || !applied) return;
        bool before = totalRows ? topRow > 0 : (firstScope > low || page > 0);
        bool after = lastScope < high || (!cells.empty() && cells.back().date < lastScope &&
            cells.back().date < high && !same_entry(value, cells.back().date, lastScope, mode));
        if (totalRows) after = topRow < totalRows - rows;
        target->update(Settings::HeaderTextDescriptor, Source::Local, box_value(header));
        target->update(Settings::HasMoreContentBeforeDescriptor, Source::Local, box_value(before));
        target->update(Settings::HasMoreContentAfterDescriptor, Source::Local, box_value(after));
        target->update(Settings::HasMoreViewsDescriptor, Source::Local, box_value(mode != Mode::Decade));
        target->update(Settings::MinViewWidthDescriptor, Source::Local, box_value(columns * 40.0));
        if (auto part = buttons[0].get())
        {
            part.Content(box_value(header));
            part.IsEnabled(mode != Mode::Decade);
        }
        if (auto part = buttons[1].get()) part.IsEnabled(before);
        if (auto part = buttons[2].get()) part.IsEnabled(after);
        refresh_items();
        update_state(true);
        process_phases();
    }

    void CalendarView::refresh_items()
    {
        for (auto const& cell : cells)
        {
            auto control = cell.control.get();
            if (!control) continue;
            bool highlight = cell.today && IsTodayHighlighted();
            bool outside = cell.outside && IsOutOfScopeEnabled();
            if (auto item = control.try_as<Day>())
            {
                auto day = get_self<CalendarViewDayItem>(item);
                day->today = highlight;
                day->outside = outside;
                day->selected = selected(cell.date);
                day->refresh();
            }
            else if (auto item = control.try_as<Controls::Button>())
            {
                auto face = item.Content().as<Controls::StackPanel>().Children();
                auto title = face.GetAt(1).as<Controls::TextBlock>();
                auto group = face.GetAt(0).as<Controls::TextBlock>();
                title.FontSize(MonthYearItemFontSize());
                title.FontFamily(MonthYearItemFontFamily());
                title.FontStyle(MonthYearItemFontStyle());
                title.FontWeight(highlight ? TodayFontWeight() : MonthYearItemFontWeight());
                title.Margin(MonthYearItemMargin());
                group.FontSize(FirstOfYearDecadeLabelFontSize());
                group.FontFamily(FirstOfYearDecadeLabelFontFamily());
                group.FontStyle(FirstOfYearDecadeLabelFontStyle());
                group.FontWeight(FirstOfYearDecadeLabelFontWeight());
                group.Margin(FirstOfYearDecadeLabelMargin());
                item.Opacity(outside ? 0.55 : 1);
                item.Background(highlight ? TodayBackground() : outside ? OutOfScopeBackground() : CalendarItemBackground());
                item.Foreground(highlight ? TodayForeground() : outside ? OutOfScopeForeground() : CalendarItemForeground());
                item.BorderBrush(CalendarItemBorderBrush());
                item.BorderThickness(CalendarItemBorderThickness());
                item.CornerRadius(CalendarItemCornerRadius());
            }
        }
    }

    std::vector<CalendarView::Day> CalendarView::recycle(RetainedDays const& retained)
    {
        std::erase_if(pending, [&](auto const& entry)
        {
            auto args = entry->get();
            auto state = get_self<CalendarViewDayItemChangingEventArgs>(args);
            if (state->InRecycleQueue() || retained.contains(state->Item().Date())) return false;
            state->reset();
            return true;
        });
        std::vector<Day> result;
        ++generation;
        auto previous = std::exchange(cells, {});
        for (auto const& cell : previous)
        {
            if (auto item = cell.control.get().try_as<Day>())
            {
                if (retained.contains(cell.date)) continue;
                get_self<CalendarViewDayItem>(item)->calendar = nullptr;
                // A recycle callback still owns this item's old data. Reuse it
                // immediately only when no more phases were requested.
                if (!changing(item, true)) result.push_back(item);
            }
        }
        for (auto& slot : panels)
        {
            auto panel = slot.get();
            if (!panel) continue;
            auto children = panel.Children();
            if (retained.empty()) children.Clear();
            else for (auto index = children.Size(); index > 0; --index)
            {
                auto day = children.GetAt(index - 1).try_as<Day>();
                if (!day || !retained.contains(day.Date())) children.RemoveAt(index - 1);
            }
        }
        return result;
    }

    bool CalendarView::changing(Day const& item, bool recycling)
    {
        constexpr auto eventName = L"Microsoft.UI.Xaml.Controls.CalendarView.CalendarViewDayItemChanging";
        if (!has_handler(eventName)) return false;
        auto args = make_self<CalendarViewDayItemChangingEventArgs>(item, recycling);
        raise<CalendarViewDayItemChangingEventArgs::Handler>(eventName, self().as<Controls::CalendarView>(), args.as<ChangingArgs>());
        if (args->pending())
        {
            auto entry = std::make_unique<mux::runtime::tracker_ref<ChangingArgs>>(tracking);
            entry->set(args.as<ChangingArgs>());
            pending.push_back(std::move(entry));
            return true;
        }
        args->reset();
        return false;
    }

    void CalendarView::process_phases()
    {
        if (processing || queued || pending.empty()) return;
        processing = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ processing };
        auto queue = DispatcherQueue();
        while (!pending.empty())
        {
            if (queue && queue.TryEnqueue(UI::Dispatching::DispatcherQueuePriority::Low, [weak = get_weak()]
            {
                if (auto view = weak.get())
                {
                    view->queued = false;
                    view->advance_phase();
                    view->process_phases();
                }
            }))
            {
                queued = true;
                break;
            }
            advance_phase();
        }
    }

    void CalendarView::advance_phase()
    {
        if (pending.empty()) return;
        auto sender = self().as<Controls::CalendarView>();
        uint32_t phase = UINT32_MAX;
        for (auto& entry : pending)
            phase = std::min(phase, get_self<CalendarViewDayItemChangingEventArgs>(entry->get())->next_phase());
        auto batch = generation;
        auto work = std::exchange(pending, {});
        for (auto& entry : work)
        {
            auto args = entry->get();
            auto state = get_self<CalendarViewDayItemChangingEventArgs>(args);
            auto item = state->Item();
            auto valid = [&]
            {
                return item && (state->InRecycleQueue() ||
                    (generation == batch && get_self<CalendarViewDayItem>(item)->calendar.get() == sender));
            };
            if (valid() && state->next_phase() == phase) state->advance(sender);
            if (valid() && state->pending()) pending.push_back(std::move(entry));
            else state->reset();
        }
    }

    void CalendarView::on_focus(Date date)
    {
        auto mode = DisplayMode();
        if (mode == Mode::Month) display = date;
        else
        {
            auto prior = picking::calendar(CalendarIdentifier());
            prior.SetDateTime(display);
            auto next = picking::calendar(CalendarIdentifier());
            next.SetDateTime(date);
            if (mode == Mode::Decade && next.FirstMonthInThisYear() <= next.LastMonthInThisYear())
                next.Month(std::clamp(prior.Month(), next.FirstMonthInThisYear(), next.LastMonthInThisYear()));
            next.Day(std::clamp(prior.Day(), next.FirstDayInThisMonth(), next.LastDayInThisMonth()));
            display = next.GetDateTime();
        }
        for (auto& cell : cells)
            if (auto item = cell.control.get()) item.IsTabStop(cell.date == date);
    }

    void CalendarView::focus_date(Date date)
    {
        auto mode = DisplayMode();
        auto value = picking::calendar(CalendarIdentifier());
        for (auto& cell : cells)
        {
            if (same_entry(value, cell.date, date, mode))
            {
                if (auto item = cell.control.get()) item.Focus(Xaml::FocusState::Keyboard);
                return;
            }
        }
    }

    void CalendarView::zoom(int delta)
    {
        auto next = int(DisplayMode()) + delta;
        if (next < 0 || next > 2) return;
        DisplayMode(static_cast<Mode>(next));
    }

    void CalendarView::change_scope(int direction)
    {
        if (cells.empty()) return;
        auto value = picking::calendar(CalendarIdentifier());
        auto [low, high] = picking::supported_range(value, MinDate(), MaxDate());
        if (low > high) return;
        auto mode = DisplayMode();
        auto edge = direction > 0 ? cells.back().date : cells.front().date;
        auto boundary = direction > 0 ? lastScope : firstScope;
        auto clipped = direction > 0 ? edge < boundary : edge > boundary;
        if (clipped && !same_entry(value, edge, boundary, mode))
            display = step(value, edge, mode, direction, low, high);
        else
            display = step(value, display, mode == Mode::Month ? Mode::Year : Mode::Decade,
                direction * (mode == Mode::Decade ? 10 : 1), low, high);
        rebuild();
    }

    void CalendarView::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using mux::runtime::Key;
        if (cells.empty() || !IsEnabled()) return;
        auto key = args.Key();
        bool control = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        if (control && (key == Key::Up || key == Key::Down))
        {
            zoom(key == Key::Up ? 1 : -1);
        }
        else if (key == Key::PageUp || key == Key::PageDown ||
            key == Key::GamepadLeftTrigger || key == Key::GamepadRightTrigger)
            change_scope(key == Key::PageUp || key == Key::GamepadLeftTrigger ? -1 : 1);
        else
        {
            auto value = picking::calendar(CalendarIdentifier());
            auto [low, high] = picking::supported_range(value, MinDate(), MaxDate());
            if (low > high) return;
            auto mode = DisplayMode();
            Date next;
            if (key == Key::Home) next = std::clamp(control ? low : firstScope, low, high);
            else if (key == Key::End) next = std::clamp(control ? high : lastScope, low, high);
            else
            {
                int delta;
                bool rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
                if (key == Key::Left) delta = rtl ? 1 : -1;
                else if (key == Key::Right) delta = rtl ? -1 : 1;
                else if (key == Key::Up) delta = -columns;
                else if (key == Key::Down) delta = columns;
                else return;
                next = step(value, display, mode, delta, low, high);
            }
            display = next;
            if (next < cells.front().date || next > cells.back().date || next < firstScope || next > lastScope) rebuild();
        }
        focus_date(display);
        args.Handled(true);
    }

    void CalendarView::scroll_rows(Controls::ScrollViewer const& scroll)
    {
        auto mode = DisplayMode();
        if (generating || adjusting || alignToRow || cells.empty() || scroll != viewers[int(mode)].get()) return;
        auto offset = scroll.VerticalOffset();
        int row = std::clamp(int(offset / rowHeight), 0, std::max(0, totalRows - rows));
        bool extra = offset > row * rowHeight;
        if (row == topRow && extra == (cells.back().slot >= rows * columns)) return;
        auto value = picking::calendar(CalendarIdentifier());
        auto [low, high] = picking::supported_range(value, MinDate(), MaxDate());
        if (low > high) return;
        int center = (row + rows / 2) * columns - leadingDays;
        display = step(value, low, mode, std::max(0, center), low, high);
        scrollRow = row;
        rebuild();
    }

    void CalendarView::OnPointerWheelChanged(Input::PointerRoutedEventArgs const& args)
    {
        if (cells.empty() || !IsEnabled()) return;
        int delta = args.GetCurrentPoint(self()).Properties().MouseWheelDelta();
        if (!delta) return;
        if (auto scroll = viewers[int(DisplayMode())].get())
        {
            auto offset = scroll.VerticalOffset() + (delta > 0 ? -rowHeight : rowHeight);
            args.Handled(scroll.ChangeView(nullptr, double(offset), nullptr, true));
        }
        else
        {
            change_scope(delta > 0 ? -1 : 1);
            args.Handled(true);
        }
    }

    hstring CalendarView::DefaultCalendarIdentifier() { return L"GregorianCalendar"; }

    bool CalendarView::DefaultIsTodayHighlighted() { return true; }

    bool CalendarView::DefaultIsOutOfScopeEnabled() { return true; }

    int32_t CalendarView::DefaultNumberOfWeeksInView() { return 6; }

    Controls::CalendarViewSelectionMode CalendarView::DefaultSelectionMode() { return Controls::CalendarViewSelectionMode::Single; }

    double CalendarView::DefaultDayItemFontSize() { return 14; }

    double CalendarView::DefaultMonthYearItemFontSize() { return 14; }

    double CalendarView::DefaultFirstOfMonthLabelFontSize() { return 10; }

    double CalendarView::DefaultFirstOfYearDecadeLabelFontSize() { return 10; }

    CalendarView::FontWeightValue CalendarView::DefaultDayItemFontWeight() { return { 400 }; }

    CalendarView::FontWeightValue CalendarView::DefaultMonthYearItemFontWeight() { return { 400 }; }

    CalendarView::FontWeightValue CalendarView::DefaultFirstOfMonthLabelFontWeight() { return { 400 }; }

    CalendarView::FontWeightValue CalendarView::DefaultFirstOfYearDecadeLabelFontWeight() { return { 400 }; }

    CalendarView::FontWeightValue CalendarView::DefaultTodayFontWeight() { return { 600 }; }

    Xaml::HorizontalAlignment CalendarView::DefaultHorizontalDayItemAlignment() { return Xaml::HorizontalAlignment::Center; }

    Xaml::VerticalAlignment CalendarView::DefaultVerticalDayItemAlignment() { return Xaml::VerticalAlignment::Center; }

    Xaml::HorizontalAlignment CalendarView::DefaultHorizontalFirstOfMonthLabelAlignment() { return Xaml::HorizontalAlignment::Center; }

    Xaml::Thickness CalendarView::DefaultCalendarItemBorderThickness() { return { 2, 2, 2, 2 }; }

    Controls::ScrollViewer CalendarView::active_viewer() { return viewers[int(DisplayMode())].get(); }
}
#endif

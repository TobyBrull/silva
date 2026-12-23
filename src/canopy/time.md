# Time & Date

We assume that there is single, universal timeline which has the character of the real numbers. Zero
on this timeline is called the "epoch". The epoch for UTC is 1970-01-01 00:00:00 (Unix epoch). In
most cases, humans don't care about granularity finer than one nanosecond, so we'll always count
time in nanoseconds. An absolute position on this timeline is called a "time-point". A relative
length on this timeline, is called a "duration". Subtracting two time-points, gives a duration. A
duration can be added or subtracted from a time-point to yield another time-point. Durations can be
added and subtracted from each other. Durations can be negative.

## Date

A "date" (`date_t`) is a number of days (i.e., revolution of the earth around itself) counted from
some reference date. This reference date may also be called the "epoch". For `date_t` specifically,
the epoch is 1970-01-01. We represent dates in the usual Gregorian calendar using the form
`YYYY-MM-DD`. A civil-date (`date_civil_t`) is a struct of three integers holding the year, month,
and day explicitly. There are two relatively short, but complicated, mathematical algorithms to
convert between a date and a civil-date.

A date is time-zone agnostic, meaning that it doesn't hold any reference to a time-zone, and the
absolute span of time that a date corresponds to is different depending on the time-zone that a date
is interpreted in.

## Time-of-day

A "time-of-day" (`time_of_day_t`) is a duration from the beginning (midnight) of some unspecified
day, again counted in nanoseconds. Like a date, a time-of-day is time-zone agnostic. We represent
time-of-days in the usual sexagesimal system as follows.
```
09:30:44/123.456.789
09:30:44/123.456        # short for 09:30:44/123.456.000
09:30:44/123            # short for 09:30:44/123.000.000
09:30:44                # short for 09:30:44/000.000.000
09:30                   # short for 09:30:00/000.000.000
09:30:44.123456789      # ISO 8601
```
A civil-time-of-day (`time_of_day_civil_t`) then is a struct of six integers holding the hour,
minute, second, millisecond, microsecond, and nanosecond explicitly.

## Time-delta

A "time-delta" (`time_delta_t`) is a duration or a length of time, as mentioned above. The string
representation is a bit idiosyncratic here, see the comment on the
`time_delta_t::{to,from}_string()` functions.

## The physical issues with time keeping

A year tries to count a revolution of the earth around the sun (rev-e-sun). A day tries to count a
revolution of the earth around itself (rev-e-self). The follow realities exist.

1. The duration of rev-e-sun and rev-e-self change slightly over time, for astronomical/physical
   reasons.
2. The duration of rev-e-sun is not anywhere close to an exact integer multiple of the duration of
   rev-e-self; it is roughly rev-e-sun = 365.2325 rev-e-self.

Point 2 means that a year cannot have a fixed number of days, since otherwise the seaons would drift
out of sync with the calendar (January would no longer be a winter month at some point). The leap
year schedule of the Gregorian calendar then makes sure that the number of days in a year is roughly
equal to the ratio rev-e-sun over rev-e-self *on average* (at least for the next few thousand
years).

A second is defined so that the duration of rev-e-self is roughly 86400 seconds (=24 hours * 60
minutes * 60 seconds). Point 1 means that any time that sticks to a strict 24 hour day will slowly
drift out of sync with the solar cycle (by around a second every few years).

## TAI time-point

TAI time counts time since the Unix epoch exactly in seconds. TAI time is the only pure way to
timekeeping that completely matches the definition of a "time-point" above. A TAI time is then
serialized as a string by dividing the number of seconds by 86400, rendering the number of days in
the Gregorian calendar, and the remainder as a corresponding time-of-day.

As explained above, this then means that TAI time slowly drifts out of sync with the solar cycle.
The solar cycle is measured by solar time, called UT1. UTC time was introduced with the goal of
regularly inserting leap seconds on top of TAI time to keep UTC time within one second of UT1. Leap
seconds (and the |UT1-UTC| < 1 second rule) were abolished in 2026, though, so after this, UTC is
just a fixed offset from TAI, precisely TAI + 37 seconds. However, to map accurately between
historical TAI and UTC times, a database of the historical leap seconds is required (in C++, this is
`std::chrono::get_tzdb().leap_seconds`).

For example, the final leap second was inserted at the end of 2016-12-31, changing the offset
between TAI and UTC from 36 to 37 seconds. The additional second in UTC can either be represented as
an extra second `23:59:60`, or by having the second `23:59:59` occur twice (as Linux system clocks
typically do, since Unix time has no representation for `23:59:60`).
```
TAI                     | UTC (extra)             | UTC (twice)
------------------------|-------------------------|------------------------
2017-01-01/00:00:34/500 | 2016-12-31/23:59:58/500 | 2016-12-31/23:59:58/500
2017-01-01/00:00:35/500 | 2016-12-31/23:59:59/500 | 2016-12-31/23:59:59/500
2017-01-01/00:00:36/500 | 2016-12-31/23:59:60/500 | 2016-12-31/23:59:59/500    # leap second
2017-01-01/00:00:37/500 | 2017-01-01/00:00:00/500 | 2017-01-01/00:00:00/500
```
All historical leap seconds were positive as shown here. The specter of a negative leap second was
one of the reason for why leap seconds were abolished.

In practice, the historical leap seconds don't really matter that much anymore. For example, the
dates 1970-01-01 and 2027-01-01 are 20_819 days appart. Strictly speaking, this means that the UTC
timestamps 1970-01-01T00:00:00Z and 2027-01-01T00:00:00Z are 20_819 days and 27 seconds appart (UTC
offset to TAI was 10 seconds at the epoch). However, for almost all practical purposes, we can just
rewrite history and pretend that they were exactly 20_819 days appart. One could refer to this new
timezone as "opportunistic, proleptic UTC". So 1970-01-01T00:01:00 official-UTC would according to
the absolute truth be exactly the same point in time as 1970-01-01T00:00:33
opportunistic-proleptic-UTC. When reading an event that happened at the historic time-point
1970-01-01T00:01:00 UTC, though, we can just treat this as if it happened at 1970-01-01T00:01:00
opportunistic-proleptic-UTC.

For this reason, in the following we don't really distinguish between offical-UTC and
opportunistic-proleptic-UTC, and just talk of UTC, which could be either, depending on the readers
preference.

## Time-point

For our basic "time-point" (`time_point_t`) we use UTC, counting the nanoseconds since the epoch,
since this is the most commonly used standard. Such timestamps/time-points are also known as Unix
Time, system-time, or std::chrono::system_clock::time_point in C++.

Serializing nanosecond count time-points to human readable form, always follows the same pattern,
regardless of TAI, UTC, or any other time-zone: the number of seconds is divided by 86400 to get the
number of days and the remainder is the time-of-day (see `time_point_naive_compose`,
`time_point_naive_decompose`; this was already explained for TAI above). A time-zone must be
included. For time-points, this can only be "Z" (Zulu, meaning UTC) or a fixed offset (as an aid to
the reader).

```
2025-05-04/13:03:44/123.456.789/Z
2025-05-04/12:03:44/123.456.789/-01:00      # Exact same as previous time-point.
2025-05-04/13:03/Z
2025-05-04T13:03:44.123456789Z              # ISO 8601
2025-05-04 12:03:44.123456789-01:00
```

## Time-zones

One can think of a "time-zone" as a function that maps time-points to time-deltas with the
time-deltas representing an offset. The offset is mostly constant, but can change every now and then
(step function). For example, DST timezones change the offset twice a year. Political decisions can
also change the offset. Another equivalent way to think of a time-zone then is as a mapping from the
timeline onto itself, with this mapping being mostly a constant offset and bijective, but there are
a few edge cases. As such it is assumed that (with a few heuristics) one can usually obtain an
(occasionally approximate, but usually exact) inverse of this time-zone function.

above TODO: explain zoned-time-point, zoned-date, and zoned-time-of-day.

## Guidelines

- ['date_t`]
    - To store a date when the time-zone doesn't really matter, like a birthday.
    - To store a date when the time-zone can be inferred otherwise, for example, when storing a
      time-series in which all dates are assumed to have the same timezone.
- [`date_civil_t`] Only temporary for date calculations.
- [`time_of_day_t`] To store a time-of-day when the time-zone doesn't really matter.
- [`time_of_day_civil_t`] Only temporary for time-of-day calculations.
- [`time_delta_t`] For timeout periods, timer intervals, and differences between time-points.
- [`time_point_t`] For keeping track of when events happened. For example, for when a log-line
  occured. A time-point can also be used for future events that are expected to occur at an absolute
  point in time.
- [`zoned_time_point_t`] To store the time of a meeting in the future. A future meeting is usually
  agreed in some time-zone, for example, 2125-07-03/09:30/NYC time. The exact time-point at which
  such a meeting will occur depends on political decision that are hard to predict.
- ['zoned_time_of_day_t`] To store a wake-up alarm, like 07:00/LON time.
- ['zoned_date_t`] To store a particular, local business day like 2023-03-07/LON.

## References

[1] https://en.wikipedia.org/wiki/ISO_8601
[2] https://www.rfc-editor.org/info/rfc3339/
[3] https://datatracker.ietf.org/doc/html/rfc9557
[4] https://www.iana.org/time-zones
[5] https://en.wikivoyage.org/wiki/Metropolitan_area_airport_codes

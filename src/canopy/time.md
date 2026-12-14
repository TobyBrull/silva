# Time & Date

We assume that there is single, universal timeline which has the character of the real numbers. Zero
on this timeline is called the "epoch". The epoch for UTC is 1970-01-01 00:00:00 (Unix epoch). In
most cases, humans don't care about granularity finer than one nanosecond, so we'll always count
time in nanoseconds. An absolute position on this timeline is called a "time-point". A relative
length on this timeline, is called a "duration". Subtracting two time-points, gives a duration. A
duration can be added or subtracted from a time-point to yield another time-point.

## Date

A "date" (`date_t`) is a number of days (i.e., revolution of the earth around itself) counted from
some reference date. The reference date may also be called the "epoch". For `date_t` specifically,
the epoch is 1970-01-01. We represent dates in the usual Gregorian calendar using the form
`YYYY-MM-DD`. A `date_civil_t` is a struct of three integers holding the year, month, and day
explicitly. There are two relatively short, but complicated, mathematical algorithms to convert
between a date and a `date_civil_t`.

A date is time-zone agnostic, meaning that it doesn't hold any reference to a time-zone, and the
absolute span of time that a date covers is different depending on the time-zone that a date is
interpreted in.

## Time-of-day

A "time-of-day" (`time_of_day_t`) is a duration from the beginning (midnight) of some unspecified
day, again counted in nanoseconds. Like a date, a time-of-day is time-zone agnostic. We represent
time-of-days in the usual sexagesimal system as follows.
```
09:30:44/123.456.789    # default in Silva
09:30:44.123456789      # ISO 8601
09:30                   # short for 09:30:00/000.000.000
```
A `time_of_day_civil_t` then is a struct of four integers holding the hour, minute, second, and
nanosecond explicitly.

## Time-delta

A "time-delta" (`time_delta_t`) is a duration or a length of time. We represent durations using the
following units.

| Short | Singular  | Plural     | Length                                   |
|-------|-----------|------------|------------------------------------------|
| `agy` | `agyear`  | `agyears`  | 365.2425 days (average Gregorian year)   |
| `agm` | `agmonth` | `agmonths` | 30.436875 days (average Gregorian month) |
| `d`   | `day`     | `days`     | 24 hours                                 |
| `h`   | `hour`    | `hours`    | 60 minutes                               |
| `m`   | `minute`  | `minutes`  | 60 seconds                               |
| `s`   | `second`  | `seconds`  | 1 second                                 |
| `ms`  | `milli`   | `millis`   | 10^-3 seconds                            |
| `us`  | `micro`   | `micros`   | 10^-6 seconds                            |
| `ns`  | `nano`    | `nanos`    | 10^-9 seconds                            |

These units can be combined with underscore characters (`_`) and numbers. For example, the string
`1.5agyears_1day_1s` would be understood.

## The physical issues with time keeping

A year tries to count a revolution of the earth around the sun (rev-e-sun). A day tries to count a
revolution of the earth around itself (rev-e-self). The follow realities exist.

1. The duration of rev-e-sun and rev-e-self change slightly over time, though, due to
   astronomical/physical reasons.
2. The duration of rev-e-sun is not anywhere close to an exact integer multiple of the duration of
   rev-e-self; it is roughly rev-e-sun = 365.2325 rev-e-self.

Point 2 means that a year cannot have a fixed number of days. The leap year schedule of the
Gregorian calendar then makes sure that the number of days in `agyear` is roughly equal to the ratio
rev-e-sun over rev-e-self (at least for the next few thousand years).

Fortunately, a second is defined so that the duration of rev-e-self is roughly 24 hours, with each
hours having exactly 60 minutes, and each minute having exactly 60 seconds (so 86400 seconds in a
day). Point 1 means that any time that sticks to a strict 24 hour day will slowly drift out of sync
with the solar cycle.

## TAI time-point

TAI time counts time since the Unix epoch exactly in seconds. Such a time is the serialized as a
string by dividing the number of seconds by 86400, rendering the number of days in the Gregorian
calendar, and a corresponding time-of-day. TAI time is the only pure way to timekeeping that
completely matches the definition of a "time-point" in the very first paragraph at the very top.

This then means, though, that TAI time slow drifts out of sync with the solar cycle. For this reason
UTC time was introduced, which is TAI time plus a leap second schedule. Historically, leap seconds
were added to UTC time to keep UTC time within one second of solar time (solar time is also called
UT1). Leap seconds were abolished in 2026, though, so after this, UTC is just a fixed offset from
TAI, namely TAI + 37 seconds. All historical leap seconds were positive, meaning that a few days in
UTC had an extra second. In any case, to map between historical TAI and UTC times, a database of the
historical leap seconds is required (in C++, this is `std::chrono::get_tzdb().leap_seconds`).

## Time-point

Ideally, we'd like to use pure TAI time for the default time-point. Given how ubiquitous UTC is,
though, and given that UTC is pretty close to pure (and basically pure after 2026) we use UTC. The
only real issue with that is that naively computed differences between time-points will be off by
the leap seconds, which usually doesn't matter.

So in the following we also call our impure UTC timestamps "time-points" (`time_point_t`).

Serializing time-points in human readable form, always follows the same pattern, regardless of TAI,
UTC, or any other time-zone. The idea basically is that the number of seconds is divided by 86400 to
get the number of days and the remainder is the time-of-day (see `time_point_naive_compose`,
`time_point_naive_decompose`). It is also possible to include a fixed offset when rendering UTC
timestamps, which just acts as a help for the reader.
```
2025-05-04/13:03:44/123.456.789             # implicitly UTC
2025-05-04/13:03:44/123/UTC
2025-05-04/12:03/-01:00
2025-05-04T13:03:44.123456789Z              # ISO 8601 for Zulu, means UTC
2025-05-04 12:03:44.123456789-01:00
```

## Time-zones

One can think of a "time-zone" as a function that maps time-points to time-deltas with the
time-deltas representing an offset. The offset is mostly constant, but can change every now and
then. For example, DST timezones, change the offset twice a year. Political decisions can also
change the offset. Another equivalent way to think of a time-zone then is as a mapping from the
timeline onto itself, with this mapping being mostly a constant offset and bijective, but there are
a few edge cases. As such it is assumed that (with a few heuristics) one can usually obtain an
(occasionally approximate, but usually exact) inverse of this time-zone function.

TODO: explain zoned-time-point, zoned-date, and zoned-time-of-day.

## Guidelines

- [`time_point_t`] For keeping track of when events happened. For example, for when a log-line
  occured. A time-point can also be used for future events that are expected to occur at an absolute
  point in time.
- [`time_delta_t`] For timeout periods, timer intervals, and differences between time-points.
- [`zoned_time_point_t`] To store the time of a meeting in the future. A future meeting is usually
  agreed in some time-zone, for example, 2125-07-03/09:30/NYC time. The exact time-point at which
  such a meeting will occur depends on political decision that are hard to predict.
- ['zoned_time_of_day_t`] To store a wake-up alarm, like 07:00/LON time.
- ['date_t`]
    - To store a date where the time-zone doesn't really matter that much, like a birthday.
    - To store a date when the time-zone can be inferred otherwise, for example, when storing a
      time-series in which all dates are assumed to have the same timezone.
- ['zoned_date_t`] To store a particular business day like 2023-03-07/LON.

## References

[1] https://en.wikipedia.org/wiki/ISO_8601
[2] https://www.rfc-editor.org/info/rfc3339/
[3] https://datatracker.ietf.org/doc/html/rfc9557
[4] https://www.iana.org/time-zones
[5] https://en.wikivoyage.org/wiki/Metropolitan_area_airport_codes

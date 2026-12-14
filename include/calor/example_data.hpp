// Calor: realistic example data for demos (calor --seed-example DAYS).
//
// Unlike --seed-demo, which logs anonymous "Demo breakfast" rows, this
// saves a small set of common foods with typical per-serving values and
// logs meals built from them, so the food list, search, day view and charts
// all have something real-looking to show. Foods are saved with source
// "Example data" and entries carry the note "example data", so they are easy
// to tell apart from real logging. Use a separate database file.
#pragma once

#include <calor/tracker.hpp>

#include <cstdint>
#include <cstddef>

namespace calor {

struct ExampleSeedResult {
    std::size_t foods_added = 0;    // example foods newly saved
    std::size_t entries_added = 0;  // 0 if the database already had entries
    std::size_t days_logged = 0;
};

// Logs `days` days of meals ending on `lastDay` (days since 1970-01-01).
// Does nothing if the database already has entries. Deterministic: the same
// arguments always produce the same data.
ExampleSeedResult seedExampleData(Tracker& t, int days, std::int64_t lastDay);

}  // namespace calor

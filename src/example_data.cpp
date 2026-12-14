// Realistic example data for demos. See include/calor/example_data.hpp.
//
// Food values are typical per-serving figures (rounded, in the spirit of
// USDA FoodData Central and common nutrition labels). They are examples for
// showing the app, not reference data.
#include <calor/example_data.hpp>

#include <cmath>
#include <random>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace calor {
namespace {

struct ExampleFood {
    const char* name;
    const char* serving;
    // calories, protein_g, carbs_g, fat_g, fiber_g, sugar_g, sodium_mg, sat_fat_g, water_ml
    double n[9];
};

// clang-format off
const ExampleFood kFoods[] = {
    // Breakfast
    {"Rolled oats, dry",                 "1/2 cup (40 g)",       {150,  5.0, 27.0,  3.0, 4.0,  1.0,    0, 0.5,   4}},
    {"Banana",                           "1 medium (118 g)",     {105,  1.3, 27.0,  0.4, 3.1, 14.4,    1, 0.1,  88}},
    {"Egg, large",                       "1 egg (50 g)",         { 72,  6.3,  0.4,  4.8, 0.0,  0.2,   71, 1.6,  38}},
    {"Whole wheat bread",                "1 slice (32 g)",       { 80,  4.0, 14.0,  1.0, 2.0,  2.0,  140, 0.2,  12}},
    {"Peanut butter",                    "2 tbsp (32 g)",        {190,  7.0,  7.0, 16.0, 2.0,  3.0,  140, 3.0,   1}},
    {"Greek yogurt, plain nonfat",       "1 container (170 g)",  {100, 17.0,  6.0,  0.7, 0.0,  5.5,   61, 0.2, 145}},
    {"Granola",                          "1/2 cup (60 g)",       {290,  7.0, 39.0, 12.0, 4.0, 12.0,   20, 2.0,   2}},
    {"Blueberries",                      "1 cup (148 g)",        { 84,  1.1, 21.0,  0.5, 3.6, 15.0,    1, 0.0, 125}},
    {"Milk, 2%",                         "1 cup (244 g)",        {122,  8.0, 12.0,  4.8, 0.0, 12.0,  115, 3.1, 218}},
    {"Coffee, brewed",                   "12 fl oz (355 ml)",    {  2,  0.4,  0.0,  0.0, 0.0,  0.0,    7, 0.0, 353}},
    {"Orange juice",                     "1 cup (248 g)",        {112,  1.7, 26.0,  0.5, 0.5, 21.0,    2, 0.1, 219}},
    {"Iced latte, 2% milk",              "16 fl oz",             {130,  8.0, 13.0,  5.0, 0.0, 11.0,  115, 3.0, 420}},
    // Lunch and dinner
    {"Chicken breast, grilled",          "4 oz (113 g)",         {187, 35.0,  0.0,  4.0, 0.0,  0.0,   84, 1.1,  73}},
    {"Brown rice, cooked",               "1 cup (195 g)",        {218,  4.5, 46.0,  1.6, 3.5,  0.7,   10, 0.3, 136}},
    {"Broccoli, steamed",                "1 cup (156 g)",        { 55,  3.7, 11.0,  0.6, 5.1,  2.2,   64, 0.1, 139}},
    {"Turkey and cheese sandwich",       "1 sandwich",           {380, 28.0, 34.0, 14.0, 4.0,  5.0, 1150, 6.0, 110}},
    {"Garden salad with ranch",          "1 bowl",               {230,  4.0, 12.0, 19.0, 3.0,  5.0,  380, 3.0, 200}},
    {"Mixed greens with vinaigrette",    "1 bowl",               {150,  2.0,  7.0, 13.0, 2.5,  3.0,  180, 1.8, 150}},
    {"Spaghetti with marinara",          "1.5 cups",             {420, 14.0, 80.0,  5.0, 6.0, 10.0,  520, 0.8, 200}},
    {"Ground beef 85% lean, cooked",     "3 oz (85 g)",          {213, 21.0,  0.0, 13.5, 0.0,  0.0,   65, 5.3,  48}},
    {"Salmon fillet, baked",             "5 oz (140 g)",         {288, 31.0,  0.0, 17.0, 0.0,  0.0,   85, 3.0,  90}},
    {"Sweet potato, baked",              "1 medium (114 g)",     {103,  2.3, 24.0,  0.2, 3.8,  7.4,   41, 0.0,  86}},
    {"Black bean burrito",               "1 burrito",            {560, 20.0, 80.0, 17.0, 13.0, 4.0, 1200, 7.0, 180}},
    {"Cheese pizza",                     "1 slice (107 g)",      {285, 12.0, 36.0, 10.0, 2.5,  3.8,  640, 4.5,  50}},
    {"Lentil soup",                      "1 cup (248 g)",        {180, 11.0, 30.0,  2.0, 8.0,  3.0,  700, 0.3, 200}},
    {"Chicken stir-fry with vegetables", "1.5 cups",             {330, 30.0, 18.0, 15.0, 4.0,  8.0,  900, 2.5, 250}},
    {"Cheeseburger",                     "1 burger",             {300, 15.0, 33.0, 12.0, 1.5,  7.0,  720, 6.0,  45}},
    {"French fries",                     "1 medium (117 g)",     {365,  4.0, 48.0, 17.0, 4.4,  0.3,  246, 2.5,  45}},
    {"Instant ramen, prepared",          "1 package",            {380,  9.0, 52.0, 14.0, 2.0,  2.0, 1730, 7.0, 400}},
    {"Macaroni and cheese, boxed",       "1 cup prepared",       {350, 10.0, 48.0, 13.0, 2.0,  7.0,  720, 4.0, 110}},
    {"Avocado",                          "1/2 fruit (100 g)",    {160,  2.0,  8.5, 14.7, 6.7,  0.7,    7, 2.1,  73}},
    // Snacks and drinks
    {"Apple",                            "1 medium (182 g)",     { 95,  0.5, 25.0,  0.3, 4.4, 19.0,    2, 0.1, 156}},
    {"Almonds",                          "1 oz (28 g)",          {164,  6.0,  6.0, 14.0, 3.5,  1.2,    0, 1.1,   1}},
    {"String cheese",                    "1 stick (28 g)",       { 80,  7.0,  1.0,  6.0, 0.0,  0.0,  200, 3.5,  14}},
    {"Tortilla chips",                   "1 oz (28 g)",          {140,  2.0, 18.0,  7.0, 1.5,  0.0,  115, 1.0,   1}},
    {"Salsa",                            "2 tbsp (32 g)",        { 10,  0.5,  2.0,  0.0, 0.5,  1.0,  230, 0.0,  28}},
    {"Dark chocolate, 70%",              "1 oz (28 g)",          {170,  2.2, 13.0, 12.0, 3.0,  7.0,    6, 7.0,   0}},
    {"Protein bar",                      "1 bar (60 g)",         {210, 20.0, 23.0,  7.0, 3.0,  3.0,  200, 3.0,   5}},
    {"Hummus",                           "2 tbsp (30 g)",        { 70,  2.0,  4.0,  5.0, 1.0,  0.0,  130, 0.7,  20}},
    {"Baby carrots",                     "10 carrots (100 g)",   { 35,  0.6,  8.0,  0.1, 2.9,  4.8,   78, 0.0,  90}},
    {"Vanilla ice cream",                "1/2 cup (66 g)",       {137,  2.3, 16.0,  7.3, 0.5, 14.0,   53, 4.5,  40}},
    {"Water",                            "16.9 fl oz bottle",    {  0,  0.0,  0.0,  0.0, 0.0,  0.0,    0, 0.0, 500}},
};
// clang-format on

using Item = std::pair<const char*, double>;  // food name, servings
using Meal = std::vector<Item>;               // first item is the main dish

const std::vector<Meal> kWeekdayBreakfasts = {
    {{"Rolled oats, dry", 1}, {"Banana", 1}, {"Milk, 2%", 0.5}, {"Coffee, brewed", 1}},
    {{"Greek yogurt, plain nonfat", 1}, {"Granola", 0.5}, {"Blueberries", 0.5}, {"Coffee, brewed", 1}},
    {{"Whole wheat bread", 2}, {"Peanut butter", 1}, {"Banana", 1}},
    {{"Protein bar", 1}, {"Iced latte, 2% milk", 1}},
    {{"Egg, large", 2}, {"Whole wheat bread", 1}, {"Coffee, brewed", 1}},
};
const std::vector<Meal> kWeekendBreakfasts = {
    {{"Egg, large", 3}, {"Whole wheat bread", 2}, {"Avocado", 0.5}, {"Orange juice", 1}},
    {{"Greek yogurt, plain nonfat", 1}, {"Granola", 1}, {"Blueberries", 1}, {"Coffee, brewed", 1}},
    {{"Rolled oats, dry", 1.5}, {"Peanut butter", 0.5}, {"Banana", 1}, {"Coffee, brewed", 1}},
};
const std::vector<Meal> kLunches = {
    {{"Turkey and cheese sandwich", 1}, {"Apple", 1}, {"Tortilla chips", 1}},
    {{"Chicken breast, grilled", 1}, {"Brown rice, cooked", 1}, {"Broccoli, steamed", 1}},
    {{"Black bean burrito", 1}},
    {{"Cheese pizza", 2}, {"Garden salad with ranch", 1}},
    {{"Lentil soup", 1.5}, {"Whole wheat bread", 2}, {"String cheese", 1}},
    {{"Chicken stir-fry with vegetables", 1}, {"Brown rice, cooked", 0.75}},
    {{"Mixed greens with vinaigrette", 1}, {"Chicken breast, grilled", 1}, {"Avocado", 0.5}, {"Whole wheat bread", 1}},
};
const std::vector<Meal> kWeekdayDinners = {
    {{"Salmon fillet, baked", 1}, {"Sweet potato, baked", 1}, {"Broccoli, steamed", 1}},
    {{"Spaghetti with marinara", 1}, {"Ground beef 85% lean, cooked", 1}, {"Mixed greens with vinaigrette", 1}},
    {{"Chicken stir-fry with vegetables", 1.5}, {"Brown rice, cooked", 1}},
    {{"Instant ramen, prepared", 1}, {"Egg, large", 1}},
    {{"Macaroni and cheese, boxed", 1.5}, {"Broccoli, steamed", 1}},
    {{"Chicken breast, grilled", 1.5}, {"Sweet potato, baked", 1}, {"Mixed greens with vinaigrette", 1}},
};
const std::vector<Meal> kWeekendDinners = {
    {{"Cheese pizza", 3}, {"Garden salad with ranch", 1}},
    {{"Cheeseburger", 1}, {"French fries", 1}},
    {{"Salmon fillet, baked", 1}, {"Brown rice, cooked", 1}, {"Broccoli, steamed", 1}},
    {{"Black bean burrito", 1}, {"Tortilla chips", 1}, {"Salsa", 1}},
};
const std::vector<Meal> kSnacks = {
    {{"Apple", 1}, {"Almonds", 1}},
    {{"String cheese", 1}},
    {{"Tortilla chips", 1}, {"Salsa", 1}},
    {{"Dark chocolate, 70%", 1}},
    {{"Hummus", 2}, {"Baby carrots", 1}},
    {{"Protein bar", 1}},
    {{"Banana", 1}, {"Peanut butter", 0.5}},
    {{"Iced latte, 2% milk", 1}},
};

// One-off entries typed in by hand (no saved food), now and then.
struct OneOff {
    const char* name;
    double n[9];
};
const OneOff kOneOffs[] = {
    {"Birthday cake slice", {350, 3.5, 50.0, 15.0, 0.7, 36.0, 300, 5.0, 25}},
    {"Movie theater popcorn, small", {370, 5.0, 40.0, 22.0, 7.0, 0.0, 600, 12.0, 5}},
    {"Pumpkin spice latte, 16 oz", {390, 14.0, 52.0, 14.0, 0.0, 50.0, 240, 9.0, 380}},
    {"Dining hall cookie", {220, 2.5, 30.0, 10.0, 1.0, 18.0, 160, 5.0, 10}},
};

}  // namespace

ExampleSeedResult seedExampleData(Tracker& t, int days, std::int64_t lastDay) {
    ExampleSeedResult r;
    if (days <= 0 || t.loggedRange()) return r;

    // Save the foods, reusing any food that already has the same name.
    std::unordered_map<std::string, Food> byName;
    for (const Food& f : t.allFoods()) byName.emplace(f.name, f);
    for (const ExampleFood& ef : kFoods) {
        if (byName.count(ef.name)) continue;
        Food f;
        f.name = ef.name;
        f.serving = ef.serving;
        f.source = "Example data";
        f.per_serving.assign(ef.n, ef.n + kNumNutrients);
        Food saved = t.addFood(std::move(f));
        byName.emplace(saved.name, std::move(saved));
        ++r.foods_added;
    }

    std::mt19937 rng(212);
    auto chance = [&](double p) { return std::uniform_real_distribution<double>(0, 1)(rng) < p; };
    auto pick = [&](const std::vector<Meal>& v) -> const Meal& { return v[rng() % v.size()]; };

    std::vector<Entry> es;
    auto log = [&](std::int64_t day, const char* meal, const char* name, double servings) {
        const Food& f = byName.at(name);
        Entry e;
        e.day = day;
        e.food_id = f.id;
        e.servings = servings;
        e.name = f.name;
        e.meal = meal;
        e.notes = "example data";
        for (std::size_t j = 0; j < kNumNutrients; ++j)
            e.nutrients[j] = std::round(f.per_serving[j] * servings * 10) / 10;
        es.push_back(std::move(e));
    };
    auto logMeal = [&](std::int64_t day, const char* meal, const Meal& m) {
        // Portion of the main dish varies a little from day to day, when it
        // is measured in cups or ounces (not for a burger or an egg).
        static const double kPortion[] = {0.75, 1, 1, 1, 1, 1.25, 1.5};
        const double portion = kPortion[rng() % 7];
        const std::string unit = byName.at(m[0].first).serving;
        const bool measured = unit.find("cup") != std::string::npos || unit.find(" oz") != std::string::npos;
        for (std::size_t i = 0; i < m.size(); ++i)
            log(day, meal, m[i].first, i == 0 && measured ? m[i].second * portion : m[i].second);
    };

    for (std::int64_t day = lastDay - days + 1; day <= lastDay; ++day) {
        if (day != lastDay && chance(0.07)) continue;  // forgot to log, like real use
        const int dow = static_cast<int>(((day + 4) % 7 + 7) % 7);  // 0 = Sunday
        const bool weekend = dow == 0 || dow == 6;
        const std::size_t before = es.size();

        if (!chance(weekend ? 0.05 : 0.12))
            logMeal(day, "breakfast", pick(weekend ? kWeekendBreakfasts : kWeekdayBreakfasts));
        logMeal(day, "lunch", pick(kLunches));
        logMeal(day, "dinner", pick(weekend || dow == 5 ? kWeekendDinners : kWeekdayDinners));

        const int snacks = 1 + static_cast<int>(rng() % 2) + (weekend ? 1 : 0);
        for (int s = 0; s < snacks; ++s) logMeal(day, "snack", pick(kSnacks));
        if (weekend && chance(0.5)) log(day, "snack", "Vanilla ice cream", 1);

        if (chance(0.08)) {
            const OneOff& o = kOneOffs[rng() % (sizeof kOneOffs / sizeof kOneOffs[0])];
            Entry e;
            e.day = day;
            e.name = o.name;
            e.meal = "snack";
            e.notes = "example data";
            e.nutrients.assign(o.n, o.n + kNumNutrients);
            es.push_back(std::move(e));
        }

        // Water bottles, logged with meals.
        static const char* kMeals[] = {"lunch", "dinner", "snack"};
        const int bottles = 2 + static_cast<int>(rng() % 3);
        for (int b = 0; b < bottles; ++b) log(day, kMeals[b % 3], "Water", 1);

        if (es.size() > before) ++r.days_logged;
    }

    t.addEntriesBulk(es);
    r.entries_added = es.size();
    return r;
}

}  // namespace calor

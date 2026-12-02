// Tests for the USDA FoodData Central importer and ranked food search.
#include <calor/tracker.hpp>
#include <calor/usda_import.hpp>

#include <cstdio>
#include <fstream>
#include <string>
#include <unistd.h>

#include "test_main.hpp"

using namespace calor;

#ifndef CALOR_FIXTURES
#error "CALOR_FIXTURES must point at tests/fixtures"
#endif

namespace {

const std::string kDir = std::string(CALOR_FIXTURES) + "/usda";

const Food* find(const UsdaResult& r, std::int64_t fdc) {
    for (const Food& f : r.foods)
        if (f.fdc_id == fdc) return &f;
    return nullptr;
}

std::string tempDir() {
    char tmpl[] = "/tmp/calor_usda_XXXXXX";
    const char* d = mkdtemp(tmpl);
    return d ? d : "";
}

void write(const std::string& path, const std::string& text) { std::ofstream(path) << text; }

}  // namespace

TEST(csv_reader_handles_quotes_bom_crlf) {
    CsvReader r(kDir + "/food.csv");
    CHECK(r.column("fdc_id") == 0);  // BOM stripped, quotes removed
    CHECK(r.column("description") == 2);
    std::vector<std::string> row;
    int n = 0;
    std::string quoted;
    while (r.next(row)) {
        ++n;
        CHECK(row.size() == 5);  // CR never leaks into the last field
        if (row[0] == "9000004") quoted = row[2];
        CHECK(row.back().find('\r') == std::string::npos);
    }
    CHECK(n == 10);
    CHECK(quoted == "Test \"quoted\" food, with comma\nand line break");
}

TEST(real_sr_legacy_record_maps_exactly) {
    const UsdaResult r = readUsda(kDir);
    CHECK(r.checked_units);
    const Food* f = find(r, 167959);
    CHECK(f != nullptr);
    if (!f) return;
    CHECK(f->name == "Snacks, popcorn, air-popped");
    CHECK(f->serving == "100 g");
    CHECK(f->source == "USDA SR Legacy");
    // Published FoodData Central values per 100 g.
    CHECK_NEAR(f->per_serving[0], 387);    // Energy, kcal (not the kJ row)
    CHECK_NEAR(f->per_serving[1], 12.9);   // Protein
    CHECK_NEAR(f->per_serving[2], 77.8);   // Carbohydrate, by difference
    CHECK_NEAR(f->per_serving[3], 4.54);   // Total lipid (fat)
    CHECK_NEAR(f->per_serving[4], 14.5);   // Fiber
    CHECK_NEAR(f->per_serving[5], 0.87);   // Total Sugars
    CHECK_NEAR(f->per_serving[6], 8);      // Sodium, mg
    CHECK_NEAR(f->per_serving[7], 0.637);  // Saturated fat
    CHECK_NEAR(f->per_serving[8], 3.32);   // Water, g -> ml
}

TEST(type_filter_energy_fallback_and_skips) {
    const UsdaResult r = readUsda(kDir);
    CHECK(r.seen_types.at("sub_sample_food") == 1);
    CHECK(find(r, 9000002) == nullptr);  // excluded data type
    CHECK(find(r, 9000005) == nullptr);  // branded is opt-in
    CHECK(find(r, 9000003) == nullptr);  // no energy reported
    CHECK(r.skipped_no_energy == 1);
    CHECK(r.skipped_implausible == 1);  // 50,000 g sugar per 100 g
    CHECK(find(r, 9000006) == nullptr);
    const Food* foundation = find(r, 9000001);
    CHECK(foundation && foundation->source == "USDA Foundation");
    if (foundation) CHECK_NEAR(foundation->per_serving[0], 118);  // Atwater specific beats general
    const Food* quoted = find(r, 9000004);
    CHECK(quoted && quoted->per_serving[3] == 0.0);  // blank amount = not reported
    CHECK(r.foods.size() == 3);
}

TEST(branded_opt_in_adds_brand) {
    UsdaOptions o;
    o.data_types = {"branded_food"};
    const UsdaResult r = readUsda(kDir, o);
    CHECK(r.foods.size() == 2);
    CHECK(find(r, 9000005) && find(r, 9000005)->name == "Test branded bar (TestBrand)");
    // Three records named "Test branded drink (Same Co)" (case differs on one):
    // the most recently modified label wins, the other two are dropped.
    CHECK(r.older_duplicates == 2);
    const Food* drink = find(r, 9000008);
    CHECK(drink && drink->name == "Test branded drink (Same Co)");
    if (drink) CHECK_NEAR(drink->per_serving[0], 120);
    CHECK(!find(r, 9000007) && !find(r, 9000009));
}

TEST(unit_mismatch_is_refused) {
    const std::string d = tempDir();
    CHECK(!d.empty());
    write(d + "/nutrient.csv", "id,name,unit_name,nutrient_nbr\n1008,Energy,kJ,208\n");
    write(d + "/food.csv", "fdc_id,data_type,description\n1,sr_legacy_food,X\n");
    write(d + "/food_nutrient.csv", "id,fdc_id,nutrient_id,amount\n1,1,1008,100\n");
    bool threw = false;
    try { readUsda(d); } catch (const std::runtime_error& e) { threw = std::string(e.what()).find("1008") != std::string::npos; }
    CHECK(threw);
    for (const char* f : {"/nutrient.csv", "/food.csv", "/food_nutrient.csv"}) std::remove((d + f).c_str());
    rmdir(d.c_str());
}

TEST(missing_column_is_reported) {
    const std::string d = tempDir();
    write(d + "/food.csv", "id,data_type,description\n1,sr_legacy_food,X\n");
    write(d + "/food_nutrient.csv", "id,fdc_id,nutrient_id,amount\n");
    bool threw = false;
    try { readUsda(d); } catch (const std::runtime_error& e) { threw = std::string(e.what()).find("fdc_id") != std::string::npos; }
    CHECK(threw);
    for (const char* f : {"/food.csv", "/food_nutrient.csv"}) std::remove((d + f).c_str());
    rmdir(d.c_str());
}

TEST(import_is_idempotent_and_protects_user_foods) {
    Tracker t(":memory:");
    Food mine;
    mine.name = "Test foundation food, raw";  // same name as an import
    mine.per_serving[0] = 50;
    mine = t.addFood(mine);

    const UsdaResult r = readUsda(kDir);
    ImportCounts c = t.importFoods(r.foods);
    CHECK(c.inserted == 2);
    CHECK(c.name_conflicts == 1);
    CHECK_NEAR(t.getFood(mine.id)->per_serving[0], 50);  // untouched

    c = t.importFoods(r.foods);  // second run updates, adds nothing
    CHECK(c.inserted == 0 && c.updated == 2);
    CHECK(t.allFoods().size() == 3);

    // Logging an imported food: servings are multiples of 100 g.
    const auto popcorn = t.searchFoods("popcorn air", 5);
    CHECK(popcorn.size() == 1);
    if (!popcorn.empty()) {
        const auto e = t.logFood(*parseDate("2026-11-13"), popcorn[0].id, 0.25, "snack", "");
        CHECK(e && calortest::near(e->nutrients[0], 96.75));
    }
}

TEST(reimport_replaces_older_version_and_keeps_links) {
    Tracker t(":memory:");
    auto food = [](std::int64_t fdc, const char* name, const char* source, double kcal) {
        Food f;
        f.name = name;
        f.serving = "100 g";
        f.fdc_id = fdc;
        f.source = source;
        f.per_serving[0] = kcal;
        return f;
    };
    t.importFoods({food(50, "Bar X (Co)", "USDA Branded", 100), food(60, "Apple, raw", "USDA SR Legacy", 52)});
    const auto old = t.searchFoods("bar x", 1);
    CHECK(old.size() == 1);
    if (old.empty()) return;
    const auto e = t.logFood(*parseDate("2026-12-01"), old[0].id, 1, "", "");
    CHECK(e.has_value());

    // A newer label for the same product: same name, new fdc_id.
    ImportCounts c = t.importFoods({food(51, "BAR X (Co)", "USDA Branded", 120)});
    CHECK(c.replaced == 1 && c.inserted == 0);
    const auto now = t.getFood(old[0].id);  // same row, so entries keep their link
    CHECK(now && now->fdc_id == 51);
    if (now) CHECK_NEAR(now->per_serving[0], 120);
    CHECK(t.entriesOnDay(*parseDate("2026-12-01")).at(0).food_id == old[0].id);
    CHECK_NEAR(t.entriesOnDay(*parseDate("2026-12-01")).at(0).nutrients[0], 100);  // history unchanged

    // Another dataset with the same name does not replace it.
    c = t.importFoods({food(70, "Apple, raw", "USDA Branded", 999)});
    CHECK(c.name_conflicts == 1 && c.replaced == 0);
    CHECK_NEAR(t.searchFoods("apple raw", 1).at(0).per_serving[0], 52);
}

TEST(search_ranks_user_foods_and_prefix_matches_first) {
    Tracker t(":memory:");
    std::vector<Food> imported;
    const char* names[] = {"Cheese, cheddar, sharp", "Cheese, cheddar", "Crackers, cheese, cheddar flavor",
                           "Soup, cheddar cheese, canned"};
    std::int64_t fdc = 1;
    for (const char* n : names) {
        Food f;
        f.name = n;
        f.serving = "100 g";
        f.fdc_id = fdc++;
        f.source = "USDA SR Legacy";
        f.per_serving[0] = 400;
        imported.push_back(f);
    }
    t.importFoods(imported);
    Food mine;
    mine.name = "My cheddar omelette";
    mine.per_serving[0] = 350;
    t.addFood(mine);

    // Each query word may match any name word, including the same one:
    // "che" prefixes "cheddar", so the omelette matches too.
    CHECK(t.searchFoods("cheddar che", 10).size() == 5);
    CHECK(t.searchFoods("cheddar soup", 10).size() == 1);
    const auto r2 = t.searchFoods("cheddar", 10);
    CHECK(r2.size() == 5);
    CHECK(!r2.empty() && r2[0].name == "My cheddar omelette");  // your foods first
    // Branded products rank below USDA reference foods.
    Food branded;
    branded.name = "Cheddar (TestBrand)";
    branded.fdc_id = 99;
    branded.source = "USDA Branded";
    branded.per_serving[0] = 400;
    t.importFoods({branded});
    const auto r4 = t.searchFoods("cheddar", 10);
    CHECK(r4.size() == 6 && r4.back().name == "Cheddar (TestBrand)");
    const auto r3 = t.searchFoods("cheese ched", 10);
    CHECK(r3.size() >= 2 && r3[0].name == "Cheese, cheddar");  // starts with first word, then shortest
}

TEST(fndds_legacy_nutrient_numbers_map) {
    const UsdaResult r = readUsda(std::string(CALOR_FIXTURES) + "/usda_fndds");
    CHECK(r.checked_units);
    CHECK(r.skipped_no_energy == 0);
    CHECK(r.foods.size() == 1);
    if (r.foods.empty()) return;
    const Food& f = r.foods[0];
    CHECK(f.source == "USDA FNDDS");
    CHECK_NEAR(f.per_serving[0], 149);   // 208 Energy
    CHECK_NEAR(f.per_serving[1], 9.99);  // 203 Protein
    CHECK_NEAR(f.per_serving[2], 1.6);   // 205 Carbohydrate
    CHECK_NEAR(f.per_serving[3], 11.0);  // 204 Fat
    CHECK_NEAR(f.per_serving[5], 1.4);   // 269 Sugars
    CHECK_NEAR(f.per_serving[6], 145);   // 307 Sodium
    CHECK_NEAR(f.per_serving[7], 3.3);   // 606 Saturated fat
    CHECK_NEAR(f.per_serving[8], 76.6);  // 255 Water
}

TEST(unit_mismatch_by_legacy_number_is_refused) {
    const std::string d = tempDir();
    write(d + "/nutrient.csv", "id,name,unit_name,nutrient_nbr\n1062,Energy,kJ,208.0\n");
    write(d + "/food.csv", "fdc_id,data_type,description\n1,survey_fndds_food,X\n");
    write(d + "/food_nutrient.csv", "id,fdc_id,nutrient_id,amount\n1,1,208,100\n");
    bool threw = false;
    try { readUsda(d); } catch (const std::runtime_error& e) { threw = std::string(e.what()).find("208") != std::string::npos; }
    CHECK(threw);
    for (const char* f : {"/nutrient.csv", "/food.csv", "/food_nutrient.csv"}) std::remove((d + f).c_str());
    rmdir(d.c_str());
}

CALOR_TEST_MAIN

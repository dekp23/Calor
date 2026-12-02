# USDA fixture

Small FoodData Central style CSVs for the importer tests.

- fdc_id 167959 (Snacks, popcorn, air-popped) uses real SR Legacy values per 100 g from
  [FoodData Central](https://fdc.nal.usda.gov/portal-data/external/167959).
- fdc_ids 9000001 to 9000006 are synthetic rows for edge cases: Atwater-only energy,
  an excluded data type, a food with no energy, a quoted name with a comma and line
  break, a blank amount, a branded food, an impossible value (50,000 g sugar), and three
  versions of one branded product (9000007-9000009) where the newest label must win.
- food.csv has a UTF-8 byte-order mark and CRLF line endings on purpose.

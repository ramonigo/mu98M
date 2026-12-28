START TRANSACTION;

INSERT INTO web_shop_products
  (name, category, section, item_index, bundle_items, item_level, has_skill,
   has_luck, option_add, excellent, durability, price_coins, image_url, sort_order)
SELECT seed.name, seed.category, seed.section, seed.item_index, seed.bundle_items,
       9, seed.has_skill, 1, 4, 0, 255, seed.price_coins,
       CONCAT('/assets/items/', seed.section, '/', seed.item_index, '.jpg'), seed.sort_order
FROM (
  SELECT 'Knight Blade' AS name, 'Armas' AS category, 0 AS section, 20 AS item_index,
         CAST(NULL AS JSON) AS bundle_items, 1 AS has_skill, 550 AS price_coins, 105 AS sort_order
  UNION ALL SELECT 'Black Reign Blade', 'Armas', 0, 21, NULL, 1, 600, 106
  UNION ALL SELECT 'Great Reign Crossbow', 'Armas', 4, 32, NULL, 1, 600, 107
  UNION ALL SELECT 'Kundun Staff', 'Armas', 5, 11, NULL, 0, 600, 108
  UNION ALL SELECT 'Great Dragon Set Completo', 'Sets completos', 8, 21,
         JSON_ARRAY(JSON_OBJECT('section',7,'index',21),JSON_OBJECT('section',8,'index',21),
                    JSON_OBJECT('section',9,'index',21),JSON_OBJECT('section',10,'index',21),
                    JSON_OBJECT('section',11,'index',21)), 0, 1300, 210
  UNION ALL SELECT 'Dark Soul Set Completo', 'Sets completos', 8, 22,
         JSON_ARRAY(JSON_OBJECT('section',7,'index',22),JSON_OBJECT('section',8,'index',22),
                    JSON_OBJECT('section',9,'index',22),JSON_OBJECT('section',10,'index',22),
                    JSON_OBJECT('section',11,'index',22)), 0, 1300, 211
  UNION ALL SELECT 'Hurricane Set Completo', 'Sets completos', 8, 23,
         JSON_ARRAY(JSON_OBJECT('section',8,'index',23),JSON_OBJECT('section',9,'index',23),
                    JSON_OBJECT('section',10,'index',23),JSON_OBJECT('section',11,'index',23)), 0, 1100, 212
  UNION ALL SELECT 'Red Spirit Set Completo', 'Sets completos', 8, 24,
         JSON_ARRAY(JSON_OBJECT('section',7,'index',24),JSON_OBJECT('section',8,'index',24),
                    JSON_OBJECT('section',9,'index',24),JSON_OBJECT('section',10,'index',24),
                    JSON_OBJECT('section',11,'index',24)), 0, 1300, 213
) AS seed
WHERE NOT EXISTS (SELECT 1 FROM web_shop_products AS existing WHERE existing.name = seed.name);

COMMIT;

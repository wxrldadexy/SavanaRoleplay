-- Add a virtual lockpick stack without changing existing quantities.
ALTER TABLE character_inventory DROP CONSTRAINT IF EXISTS chk_inventory_item;
ALTER TABLE character_inventory ADD CONSTRAINT chk_inventory_item CHECK(item_id BETWEEN 1 AND 10);
INSERT IGNORE INTO character_inventory(character_id,item_id,quantity) SELECT id,10,0 FROM characters;
INSERT IGNORE INTO schema_migrations(version) VALUES (46);

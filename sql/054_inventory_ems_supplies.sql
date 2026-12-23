-- Expand the inventory catalogue for EMS depot supplies:
-- item 11 = Tibbi canta, item 12 = Biber gazi. Existing stacks and zero-row refill rules stay intact.
ALTER TABLE character_inventory DROP CONSTRAINT IF EXISTS chk_inventory_item;
ALTER TABLE character_inventory ADD CONSTRAINT chk_inventory_item CHECK (item_id BETWEEN 1 AND 12);
INSERT IGNORE INTO character_inventory(character_id,item_id,quantity)
SELECT c.id, n.item_id, 0 FROM characters c CROSS JOIN
 (SELECT 11 AS item_id UNION ALL SELECT 12) n;
INSERT IGNORE INTO schema_migrations(version) VALUES(54);

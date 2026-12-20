-- Additive inventory expansion; existing quantities and character records are kept.
ALTER TABLE character_inventory DROP CONSTRAINT IF EXISTS chk_inventory_item;
ALTER TABLE character_inventory ADD CONSTRAINT chk_inventory_item CHECK (item_id BETWEEN 1 AND 9);
ALTER TABLE character_inventory DROP CONSTRAINT IF EXISTS chk_inventory_unique;
ALTER TABLE character_inventory ADD CONSTRAINT chk_inventory_unique CHECK (item_id NOT IN (6,7,8) OR quantity <= 1);
INSERT IGNORE INTO character_inventory(character_id,item_id,quantity)
SELECT c.id, n.item_id, 0 FROM characters c CROSS JOIN
 (SELECT 6 AS item_id UNION ALL SELECT 7 UNION ALL SELECT 8 UNION ALL SELECT 9) n;
-- Unique, permanent serial number per issued virtual weapon. One active item per character.
CREATE TABLE IF NOT EXISTS character_weapons (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
 character_id INT NOT NULL UNIQUE,
 model SMALLINT UNSIGNED NOT NULL,
 issued_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(character_id) REFERENCES characters(id),
 CHECK(model IN (22,25,28))
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(22);

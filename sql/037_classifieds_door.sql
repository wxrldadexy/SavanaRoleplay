-- Customized interior door and classifieds-only transition (preserve history).
ALTER TABLE houses
 ADD COLUMN IF NOT EXISTS entry_custom TINYINT NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS entry_x DOUBLE NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS entry_y DOUBLE NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS entry_z DOUBLE NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS entry_a DOUBLE NOT NULL DEFAULT 0;
UPDATE vehicle_sale_listings SET market_id=NULL,bay=NULL WHERE market_id IS NOT NULL OR bay IS NOT NULL;
INSERT IGNORE INTO factions(name,kind) VALUES('SNVNEWS',1);
INSERT IGNORE INTO schema_migrations(version) VALUES(37);

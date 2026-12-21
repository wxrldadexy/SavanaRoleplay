-- Daily real-time lease invoices, configurable taxes, and persistent parking.
ALTER TABLE houses ADD COLUMN IF NOT EXISTS rent_daily INT NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS rent_next_at INT NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS tax_next_at INT NOT NULL DEFAULT 0;
ALTER TABLE character_vehicles ADD COLUMN IF NOT EXISTS parked TINYINT NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS tax_next_at INT NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS tax_seized TINYINT NOT NULL DEFAULT 0;
CREATE TABLE IF NOT EXISTS billing_config (
 id TINYINT NOT NULL PRIMARY KEY, house_bps INT NOT NULL DEFAULT 10, vehicle_bps INT NOT NULL DEFAULT 15,
 late_percent INT NOT NULL DEFAULT 5, late_days INT NOT NULL DEFAULT 3,
 rent_cancel_days INT NOT NULL DEFAULT 3, restrict_days INT NOT NULL DEFAULT 7, seize_days INT NOT NULL DEFAULT 30,
 warning_days INT NOT NULL DEFAULT 15
) ENGINE=InnoDB;
INSERT IGNORE INTO billing_config(id) VALUES(1);
CREATE TABLE IF NOT EXISTS character_bills (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY, kind TINYINT NOT NULL, asset_id INT NOT NULL,
 payer_id INT NOT NULL, payee_id INT NULL, due_at INT NOT NULL, amount INT NOT NULL,
 penalty INT NOT NULL DEFAULT 0, paid_at INT NOT NULL DEFAULT 0, lease_end INT NOT NULL DEFAULT 0,
 UNIQUE KEY uq_bill_event(kind,asset_id,payer_id,due_at), KEY idx_bills_payer(payer_id,paid_at,due_at),
 KEY idx_bills_asset(kind,asset_id,paid_at,due_at)
) ENGINE=InnoDB;
UPDATE houses SET tax_next_at=UNIX_TIMESTAMP()+86400 WHERE owner_id IS NOT NULL AND tax_next_at=0;
UPDATE character_vehicles SET tax_next_at=UNIX_TIMESTAMP()+86400 WHERE tax_next_at=0;
ALTER TABLE public_service_points ADD COLUMN IF NOT EXISTS heading DOUBLE NOT NULL DEFAULT 0;
-- Existing 7-day rentals were prepaid; do not retroactively bill them.
ALTER TABLE character_weapons ADD COLUMN IF NOT EXISTS native_ammo INT NOT NULL DEFAULT 0;
UPDATE character_weapons w JOIN character_inventory i ON i.character_id=w.character_id AND i.item_id=9 SET w.native_ammo=i.quantity WHERE w.storage_kind=0 AND NOT EXISTS (SELECT 1 FROM schema_migrations WHERE version=34);
UPDATE character_inventory SET quantity=0 WHERE item_id IN (8,9) AND NOT EXISTS (SELECT 1 FROM schema_migrations WHERE version=34);
CREATE TABLE IF NOT EXISTS character_bats (
 character_id INT NOT NULL PRIMARY KEY, FOREIGN KEY(character_id) REFERENCES characters(id) ON DELETE CASCADE
) ENGINE=InnoDB;
SET @kind_check=(SELECT CONSTRAINT_NAME FROM information_schema.CHECK_CONSTRAINTS WHERE CONSTRAINT_SCHEMA=DATABASE() AND TABLE_NAME='public_service_points' AND CHECK_CLAUSE LIKE '%kind%' LIMIT 1);
SET @drop_kind=IF(@kind_check IS NULL,'SELECT 1',CONCAT('ALTER TABLE public_service_points DROP CONSTRAINT `',REPLACE(@kind_check,'`','``'),'`'));
PREPARE drop_kind FROM @drop_kind; EXECUTE drop_kind; DEALLOCATE PREPARE drop_kind;
ALTER TABLE public_service_points ADD CONSTRAINT chk_public_kind CHECK(kind IN (0,1,2,5,6));
INSERT IGNORE INTO schema_migrations(version) VALUES(34);

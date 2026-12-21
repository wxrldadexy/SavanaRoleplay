-- Persistent edited shutters, Ammu-Nation addresses and centralized government accounts.
CREATE TABLE IF NOT EXISTS garage_door_overrides (
 door_id SMALLINT UNSIGNED PRIMARY KEY,
 x FLOAT NOT NULL,y FLOAT NOT NULL,z FLOAT NOT NULL,
 rx FLOAT NOT NULL,ry FLOAT NOT NULL,rz FLOAT NOT NULL,
 CHECK(door_id BETWEEN 1 AND 18)
) ENGINE=InnoDB;
SET @old_kind_check=(SELECT CONSTRAINT_NAME FROM information_schema.CHECK_CONSTRAINTS WHERE CONSTRAINT_SCHEMA=DATABASE() AND TABLE_NAME='property_addresses' AND CHECK_CLAUSE LIKE '%kind%' LIMIT 1);
SET @drop_kind=IF(@old_kind_check IS NULL,'SELECT 1',CONCAT('ALTER TABLE property_addresses DROP CONSTRAINT `',REPLACE(@old_kind_check,'`','``'),'`'));
PREPARE stmt FROM @drop_kind; EXECUTE stmt; DEALLOCATE PREPARE stmt;
ALTER TABLE property_addresses ADD CONSTRAINT chk_address_kind CHECK(kind BETWEEN 1 AND 5);
ALTER TABLE city_budget ADD COLUMN IF NOT EXISTS last_source VARCHAR(40) NOT NULL DEFAULT 'legacy',
 ADD COLUMN IF NOT EXISTS last_actor INT NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS last_ref INT NOT NULL DEFAULT 0;
CREATE TABLE IF NOT EXISTS government_ledger (
 id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
 amount BIGINT NOT NULL, source VARCHAR(40) NOT NULL,
 actor_id INT NOT NULL DEFAULT 0, reference_id INT NOT NULL DEFAULT 0,
 balance_after BIGINT UNSIGNED NOT NULL, created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB;
DROP TRIGGER IF EXISTS government_budget_audit;
CREATE TRIGGER government_budget_audit AFTER UPDATE ON city_budget FOR EACH ROW
 INSERT INTO government_ledger(amount,source,actor_id,reference_id,balance_after)
 SELECT CAST(NEW.balance AS SIGNED)-CAST(OLD.balance AS SIGNED),NEW.last_source,NEW.last_actor,NEW.last_ref,NEW.balance WHERE NEW.balance<>OLD.balance;
DROP TRIGGER IF EXISTS city_economy_tax;
CREATE TRIGGER city_economy_tax AFTER INSERT ON economy_ledger FOR EACH ROW
 UPDATE city_budget SET balance=balance+NEW.tax,collected=collected+NEW.tax,last_source='economy_tax',last_actor=NEW.character_id,last_ref=NEW.reference_id WHERE id=1;
START TRANSACTION;
INSERT INTO property_addresses(code,kind,entity_id)
 SELECT f.code,5,p.entity_id FROM
 (SELECT slot+1 AS entity_id,ROW_NUMBER() OVER(ORDER BY slot) AS n FROM public_service_points s WHERE kind=6 AND NOT EXISTS(SELECT 1 FROM property_addresses a WHERE a.kind=5 AND a.entity_id=s.slot+1)) p
 LEFT JOIN (SELECT s.seq AS code,ROW_NUMBER() OVER(ORDER BY RAND()) AS n FROM seq_1_to_9999 s LEFT JOIN property_addresses a ON a.code=s.seq WHERE a.code IS NULL) f ON f.n=p.n;
INSERT IGNORE INTO factions(name,kind) VALUES('Government of Savana City',1);
INSERT INTO city_factions(faction_id,category) SELECT id,3 FROM factions WHERE name='Government of Savana City' ON DUPLICATE KEY UPDATE category=3;
INSERT INTO government_ledger(amount,source,balance_after) SELECT balance,'opening',balance FROM city_budget WHERE id=1 AND balance>0 AND NOT EXISTS(SELECT 1 FROM schema_migrations WHERE version=35);
SET @state_market_cash=(SELECT COALESCE(SUM(cash),0) FROM businesses WHERE owner_character_id IS NULL);
UPDATE city_budget SET balance=balance+@state_market_cash,collected=collected+@state_market_cash,last_source='market_opening',last_actor=0,last_ref=0 WHERE id=1 AND NOT EXISTS(SELECT 1 FROM schema_migrations WHERE version=35);
UPDATE businesses SET cash=0 WHERE owner_character_id IS NULL AND NOT EXISTS(SELECT 1 FROM schema_migrations WHERE version=35);
-- Repair only saved positions outside the old shop doorway, not valid shoppers.
UPDATE character_positions SET y=-185.8,z=1003.5469 WHERE world_id BETWEEN 2001 AND 2128 AND interior_id=17 AND x BETWEEN -27.5 AND -24 AND y BETWEEN -192 AND -188.3 AND NOT EXISTS(SELECT 1 FROM schema_migrations WHERE version=35);
UPDATE character_positions SET y=-107.8,z=1005.13 WHERE world_id BETWEEN 3001 AND 3128 AND interior_id=15 AND x BETWEEN 206 AND 210 AND y BETWEEN -113 AND -110 AND NOT EXISTS(SELECT 1 FROM schema_migrations WHERE version=35);
INSERT IGNORE INTO schema_migrations(version) VALUES(35);
COMMIT;

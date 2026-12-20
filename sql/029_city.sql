-- v0.31–0.40: additive, persistent simulation data, existing records unchanged.
CREATE TABLE IF NOT EXISTS city_factions (
 faction_id INT PRIMARY KEY, category TINYINT UNSIGNED NOT NULL DEFAULT 1,
 treasury INT UNSIGNED NOT NULL DEFAULT 0, description VARCHAR(96) CHARACTER SET ascii NOT NULL DEFAULT '',
 FOREIGN KEY(faction_id) REFERENCES factions(id), CHECK(category BETWEEN 1 AND 3), CHECK(treasury<=1000000)
) ENGINE=InnoDB;
INSERT IGNORE INTO city_factions(faction_id,category) SELECT id,3 FROM factions WHERE kind=2 OR name='All Saints Medical Services';
CREATE TABLE IF NOT EXISTS city_faction_ledger (
 id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY, faction_id INT NOT NULL, actor_id INT NOT NULL,
 amount INT NOT NULL, kind TINYINT UNSIGNED NOT NULL, created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(faction_id) REFERENCES factions(id), FOREIGN KEY(actor_id) REFERENCES characters(id), KEY idx_city_faction(faction_id,id), CHECK(kind BETWEEN 1 AND 3)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS city_budget (
 id TINYINT PRIMARY KEY, balance BIGINT UNSIGNED NOT NULL DEFAULT 0, collected BIGINT UNSIGNED NOT NULL DEFAULT 0, allocated BIGINT UNSIGNED NOT NULL DEFAULT 0, CHECK(id=1)
) ENGINE=InnoDB;
INSERT IGNORE INTO city_budget(id) VALUES(1);
CREATE TRIGGER IF NOT EXISTS city_economy_tax AFTER INSERT ON economy_ledger FOR EACH ROW UPDATE city_budget SET balance=balance+NEW.tax,collected=collected+NEW.tax WHERE id=1;
ALTER TABLE character_vehicles ADD COLUMN IF NOT EXISTS city_wheel SMALLINT UNSIGNED NOT NULL DEFAULT 0;
ALTER TABLE character_vehicles ADD COLUMN IF NOT EXISTS city_impound TINYINT UNSIGNED NOT NULL DEFAULT 0;
CREATE TABLE IF NOT EXISTS city_service_history (
 id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY, vehicle_id INT NOT NULL, payer_id INT NOT NULL, mechanic_id INT NULL,
 kind TINYINT UNSIGNED NOT NULL, amount INT UNSIGNED NOT NULL, created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(vehicle_id) REFERENCES character_vehicles(id), FOREIGN KEY(payer_id) REFERENCES characters(id), FOREIGN KEY(mechanic_id) REFERENCES characters(id),
 KEY idx_city_service(vehicle_id,id), CHECK(kind BETWEEN 1 AND 4)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS city_traffic (
 character_id INT PRIMARY KEY, points TINYINT UNSIGNED NOT NULL DEFAULT 0, suspended_until INT UNSIGNED NOT NULL DEFAULT 0,
 debt INT UNSIGNED NOT NULL DEFAULT 0, FOREIGN KEY(character_id) REFERENCES characters(id), CHECK(points<=12), CHECK(debt<=100000)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS city_citations (
 id INT AUTO_INCREMENT PRIMARY KEY, character_id INT NOT NULL, officer_id INT NOT NULL, violation TINYINT UNSIGNED NOT NULL,
 points TINYINT UNSIGNED NOT NULL, amount INT UNSIGNED NOT NULL, issued_at INT UNSIGNED NOT NULL,
 KEY idx_city_ticket(character_id,issued_at), FOREIGN KEY(character_id) REFERENCES characters(id), FOREIGN KEY(officer_id) REFERENCES characters(id),
 CHECK(violation BETWEEN 1 AND 3), CHECK(points BETWEEN 1 AND 4)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS city_impounds (
 id INT AUTO_INCREMENT PRIMARY KEY, vehicle_id INT NOT NULL, citation_id INT UNIQUE NOT NULL, officer_id INT NOT NULL, release_at INT UNSIGNED NOT NULL DEFAULT 0, active TINYINT NULL DEFAULT 1, UNIQUE KEY idx_city_impound_active(vehicle_id,active), CHECK(active IS NULL OR active=1),
 FOREIGN KEY(vehicle_id) REFERENCES character_vehicles(id), FOREIGN KEY(citation_id) REFERENCES city_citations(id), FOREIGN KEY(officer_id) REFERENCES characters(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS city_ads (
 character_id INT PRIMARY KEY, body VARCHAR(320) CHARACTER SET ascii NOT NULL, number INT NOT NULL,
 expires_at INT UNSIGNED NOT NULL, KEY idx_city_ads(expires_at), FOREIGN KEY(character_id) REFERENCES characters(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS city_whitelist_applications (
 account_id INT PRIMARY KEY, body VARCHAR(140) CHARACTER SET ascii NOT NULL,
 submitted_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY(account_id) REFERENCES accounts(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS city_whitelist_review (
 id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY, account_id INT NOT NULL, decision TINYINT UNSIGNED NOT NULL,
 created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP, KEY idx_whitelist_review(account_id,id), FOREIGN KEY(account_id) REFERENCES accounts(id), CHECK(decision IN (1,2))
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(29);

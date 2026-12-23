-- v0.18-v0.20: independent businesses; government markets remain untouched.
CREATE TABLE IF NOT EXISTS character_economy (
 character_id INT NOT NULL PRIMARY KEY,
 active_seconds SMALLINT UNSIGNED NOT NULL DEFAULT 0,
 jobs_done INT UNSIGNED NOT NULL DEFAULT 0,
 paydays INT UNSIGNED NOT NULL DEFAULT 0,
 FOREIGN KEY(character_id) REFERENCES characters(id),
 CHECK(active_seconds<=3600)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS private_businesses (
 id INT NOT NULL PRIMARY KEY,
 owner_character_id INT NULL,
 cash INT UNSIGNED NOT NULL DEFAULT 0,
 stock SMALLINT UNSIGNED NOT NULL DEFAULT 0,
 price INT UNSIGNED NOT NULL,
 sale_price INT UNSIGNED NOT NULL,
 FOREIGN KEY(owner_character_id) REFERENCES characters(id),
 CHECK(cash<=1000000), CHECK(stock<=1000), CHECK(price BETWEEN 1 AND 1000)
) ENGINE=InnoDB;
INSERT IGNORE INTO private_businesses(id,price,sale_price) VALUES (1,15,15000),(2,25,20000),(3,45,25000);
CREATE TABLE IF NOT EXISTS economy_ledger (
 id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
 character_id INT NOT NULL,
 kind TINYINT UNSIGNED NOT NULL,
 reference_id INT NOT NULL DEFAULT 0,
 gross INT UNSIGNED NOT NULL,
 tax INT UNSIGNED NOT NULL,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(character_id) REFERENCES characters(id),
 KEY idx_economy_character(character_id,id),
 CHECK(kind BETWEEN 1 AND 3), CHECK(tax<=gross)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(23);

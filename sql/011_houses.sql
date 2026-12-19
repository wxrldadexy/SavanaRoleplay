-- v0.9 additive property migration. No existing data removed.
CREATE TABLE IF NOT EXISTS houses (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
 x FLOAT NOT NULL, y FLOAT NOT NULL, z FLOAT NOT NULL, angle FLOAT NOT NULL,
 preset TINYINT UNSIGNED NOT NULL DEFAULT 1,
 price INT NOT NULL, rent INT NOT NULL DEFAULT 0,
 owner_id INT NULL, tenant_id INT NULL, rent_until INT NOT NULL DEFAULT 0,
 locked TINYINT UNSIGNED NOT NULL DEFAULT 1, enabled TINYINT UNSIGNED NOT NULL DEFAULT 1,
 FOREIGN KEY(owner_id) REFERENCES characters(id), FOREIGN KEY(tenant_id) REFERENCES characters(id),
 CHECK(price BETWEEN 1 AND 1000000), CHECK(rent BETWEEN 0 AND 1000000), CHECK(preset BETWEEN 1 AND 3)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS house_keys (
 house_id INT NOT NULL, character_id INT NOT NULL,
 PRIMARY KEY(house_id,character_id), FOREIGN KEY(house_id) REFERENCES houses(id),
 FOREIGN KEY(character_id) REFERENCES characters(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS house_storage (
 house_id INT NOT NULL, item_id TINYINT UNSIGNED NOT NULL, quantity INT NOT NULL DEFAULT 0,
 PRIMARY KEY(house_id,item_id), FOREIGN KEY(house_id) REFERENCES houses(id),
 CHECK(item_id BETWEEN 1 AND 3), CHECK(quantity BETWEEN 0 AND 100)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(11);

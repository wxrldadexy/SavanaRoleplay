-- Persistent player vehicles; owner key and shared key grants are character-scoped.
CREATE TABLE IF NOT EXISTS character_vehicles (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
 owner_character_id INT NOT NULL,
 model SMALLINT UNSIGNED NOT NULL,
 color1 SMALLINT UNSIGNED NOT NULL, color2 SMALLINT UNSIGNED NOT NULL,
 x DOUBLE NOT NULL, y DOUBLE NOT NULL, z DOUBLE NOT NULL, angle DOUBLE NOT NULL,
 fuel DOUBLE NOT NULL DEFAULT 100, mileage DOUBLE NOT NULL DEFAULT 0,
 health DOUBLE NOT NULL DEFAULT 1000, locked TINYINT NOT NULL DEFAULT 1,
 panels INT NOT NULL DEFAULT 0, doors INT NOT NULL DEFAULT 0, lights INT NOT NULL DEFAULT 0, tires INT NOT NULL DEFAULT 0,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 KEY idx_vehicle_owner(owner_character_id),
 FOREIGN KEY(owner_character_id) REFERENCES characters(id),
 CHECK(model IN (401,405,426,489,560,562)),
 CHECK(color1 BETWEEN 0 AND 255 AND color2 BETWEEN 0 AND 255),
 CHECK(fuel BETWEEN 0 AND 100 AND mileage>=0 AND health BETWEEN 250 AND 1000 AND locked IN (0,1))
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS vehicle_keys (
 vehicle_id INT NOT NULL, character_id INT NOT NULL,
 PRIMARY KEY(vehicle_id,character_id),
 FOREIGN KEY(vehicle_id) REFERENCES character_vehicles(id) ON DELETE CASCADE,
 FOREIGN KEY(character_id) REFERENCES characters(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS vehicle_trunk (
 vehicle_id INT NOT NULL, item_id TINYINT UNSIGNED NOT NULL,
 quantity SMALLINT UNSIGNED NOT NULL DEFAULT 0,
 PRIMARY KEY(vehicle_id,item_id),
 FOREIGN KEY(vehicle_id) REFERENCES character_vehicles(id) ON DELETE CASCADE,
 CHECK(item_id BETWEEN 1 AND 3 AND quantity<=100)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(9);

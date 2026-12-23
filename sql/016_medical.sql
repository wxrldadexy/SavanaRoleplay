-- Preserve medical state, original location, health, and approved CK without deleting assets.
CREATE TABLE IF NOT EXISTS character_medical (
 character_id INT NOT NULL PRIMARY KEY,
 condition_code TINYINT UNSIGNED NOT NULL DEFAULT 0 CHECK(condition_code BETWEEN 0 AND 3),
 until_at INT UNSIGNED NOT NULL DEFAULT 0,
 health TINYINT UNSIGNED NOT NULL DEFAULT 100 CHECK(health BETWEEN 1 AND 100),
 x FLOAT NOT NULL DEFAULT 0,y FLOAT NOT NULL DEFAULT 0,z FLOAT NOT NULL DEFAULT 0,angle FLOAT NOT NULL DEFAULT 0,
 world_id INT NOT NULL DEFAULT 0,interior_id INT NOT NULL DEFAULT 0,
 cause INT NOT NULL DEFAULT 0,
 FOREIGN KEY(character_id) REFERENCES characters(id)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(16);

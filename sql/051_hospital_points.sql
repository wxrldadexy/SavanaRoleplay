-- Additive only; no character, faction, inventory or EMS record is reset.
CREATE TABLE IF NOT EXISTS hospital_points (
 point_id TINYINT UNSIGNED NOT NULL PRIMARY KEY,
 x DOUBLE NOT NULL, y DOUBLE NOT NULL, z DOUBLE NOT NULL, angle DOUBLE NOT NULL,
 CHECK (point_id BETWEEN 0 AND 9), CHECK (angle BETWEEN 0 AND 360)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(51);

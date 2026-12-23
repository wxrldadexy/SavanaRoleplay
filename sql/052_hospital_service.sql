-- Additive hospital service update; no character data is reset.
CREATE TABLE IF NOT EXISTS hospital_doors (
 prop_id SMALLINT UNSIGNED PRIMARY KEY,
 pair_id SMALLINT NOT NULL DEFAULT -1,
 min_rank TINYINT UNSIGNED NOT NULL,
 locked TINYINT UNSIGNED NOT NULL DEFAULT 1,
 CHECK (prop_id < 715), CHECK (pair_id BETWEEN -1 AND 714),
 CHECK (min_rank BETWEEN 1 AND 9), CHECK (locked IN (0,1))
) ENGINE=InnoDB;
-- Remove obsolete individual equipment markers; slot 3 is reserved for the new depot.
DELETE FROM hospital_points WHERE point_id BETWEEN 3 AND 9;
INSERT IGNORE INTO schema_migrations(version) VALUES(52);

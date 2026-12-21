-- Add physical shared vehicle keys; retain old grants as historical migration input.
CREATE TABLE IF NOT EXISTS vehicle_key_items (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
 vehicle_id INT NOT NULL, character_id INT NOT NULL,
 KEY idx_vehicle_key_holder(character_id,vehicle_id),
 FOREIGN KEY(vehicle_id) REFERENCES character_vehicles(id) ON DELETE CASCADE,
 FOREIGN KEY(character_id) REFERENCES characters(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS repair_markers (
 marker_index TINYINT UNSIGNED NOT NULL PRIMARY KEY,
 x DOUBLE NOT NULL, y DOUBLE NOT NULL, z DOUBLE NOT NULL
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS phone_pose_settings (
 id TINYINT UNSIGNED NOT NULL PRIMARY KEY, read_ms INT NOT NULL DEFAULT 0,
 CHECK(read_ms=0 OR read_ms BETWEEN 300 AND 3600)
) ENGINE=InnoDB;
INSERT IGNORE INTO phone_pose_settings(id,read_ms) VALUES(1,0);
START TRANSACTION;
-- Seed candidate outdoor ATMs once; existing admin-placed machines are not overwritten.
INSERT INTO map_atms(x,y,z,angle)
 SELECT a.x,a.y,a.z,a.angle FROM (
 SELECT 1830.6 AS x,-1843.4 AS y,13.56 AS z,90.0 AS angle
 UNION ALL SELECT 1349.8,-1758.3,13.51,90
 UNION ALL SELECT 1312.5,-897.8,39.57,90
 UNION ALL SELECT 997.4,-919.9,42.24,90
 UNION ALL SELECT -184.0,1034.8,19.83,90
 UNION ALL SELECT -1559.6,-2733.0,48.74,270
 UNION ALL SELECT 2455.5,2065.2,10.85,270
 UNION ALL SELECT 1934.3,2307.2,10.82,90
 UNION ALL SELECT 2244.7,2396.3,10.82,90
 UNION ALL SELECT 2191.4,1991.0,12.30,90
 UNION ALL SELECT 2094.8,2224.2,11.06,90
 UNION ALL SELECT 2881.8,2453.3,11.06,90
 UNION ALL SELECT 2543.7,1972.3,10.82,90
 UNION ALL SELECT -2372.3,910.3,45.46,270
 UNION ALL SELECT -2023.0,156.0,29.0,270
 UNION ALL SELECT 1654.0,1733.3,11.02,90
 UNION ALL SELECT 2241.5,-1665.4,15.48,90
 ) a WHERE NOT EXISTS(SELECT 1 FROM schema_migrations WHERE version=31)
 AND NOT EXISTS(SELECT 1 FROM map_atms m WHERE ABS(m.x-a.x)<8 AND ABS(m.y-a.y)<8)
 AND (SELECT COUNT(*) FROM map_atms)<48;
INSERT INTO vehicle_key_items(vehicle_id,character_id)
 SELECT k.vehicle_id,k.character_id FROM vehicle_keys k
 WHERE NOT EXISTS (SELECT 1 FROM schema_migrations WHERE version=31);
-- Rental access replaces old transferable house keys. Reissue exactly one per active renter.
DELETE FROM house_key_items WHERE NOT EXISTS (SELECT 1 FROM schema_migrations WHERE version=31);
INSERT INTO house_key_items(house_id,character_id)
 SELECT id,tenant_id FROM houses WHERE enabled=1 AND tenant_id IS NOT NULL
 AND rent_until>UNIX_TIMESTAMP() AND NOT EXISTS (SELECT 1 FROM schema_migrations WHERE version=31);
INSERT IGNORE INTO schema_migrations(version) VALUES(31);
COMMIT;

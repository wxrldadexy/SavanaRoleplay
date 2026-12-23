-- All former fixed service points are now retired. Retain old businesses/stock,
-- ATM data, police/hospital overrides and other persistent character data.
CREATE TABLE IF NOT EXISTS public_service_points (
 kind TINYINT UNSIGNED NOT NULL,
 slot SMALLINT UNSIGNED NOT NULL,
 enabled TINYINT UNSIGNED NOT NULL DEFAULT 1,
 x DOUBLE NOT NULL, y DOUBLE NOT NULL, z DOUBLE NOT NULL,
 PRIMARY KEY(kind,slot),
 CHECK(kind IN (0,1,2,5)), CHECK(slot < 128), CHECK(enabled IN (0,1))
) ENGINE=InnoDB;
ALTER TABLE phone_pose_settings ADD COLUMN IF NOT EXISTS read_speed DECIMAL(3,1) NOT NULL DEFAULT 4.1;
START TRANSACTION;
-- Relocate characters saved inside the old fixed market/Binco interiors to
-- their last known exterior doors, including admin-edited marker positions.
UPDATE character_positions p
JOIN (
 SELECT 0 AS kind,0 AS slot,1492.50 AS x,-1769.00 AS y,18.30 AS z
 UNION ALL SELECT 0,1,1833.54,-1843.38,13.56
 UNION ALL SELECT 0,2,1352.31,-1758.30,13.51
 UNION ALL SELECT 0,3,1315.49,-897.84,39.57
 UNION ALL SELECT 0,4,1000.33,-919.92,42.24
 UNION ALL SELECT 0,5,-181.00,1034.83,19.83
 UNION ALL SELECT 0,6,-1562.63,-2732.98,48.74
 UNION ALL SELECT 0,7,2452.47,2065.15,10.85
 UNION ALL SELECT 0,8,1937.25,2307.17,10.82
 UNION ALL SELECT 0,9,2247.66,2396.26,10.82
 UNION ALL SELECT 0,10,2194.38,1991.02,12.30
 UNION ALL SELECT 0,11,2097.76,2224.20,11.06
 UNION ALL SELECT 0,12,2884.83,2453.28,11.06
 UNION ALL SELECT 0,13,2546.71,1972.28,10.82
 UNION ALL SELECT 1,0,2244.47,-1665.36,15.48
 UNION ALL SELECT 1,1,-2375.32,910.29,45.46
 UNION ALL SELECT 1,2,1657.01,1733.33,11.02
 UNION ALL SELECT 1,3,2102.69,2257.49,11.06
) d ON p.world_id=(CASE d.kind WHEN 0 THEN 2001 ELSE 3001 END)+d.slot
LEFT JOIN map_markers m ON m.kind=d.kind AND m.marker_index=d.slot
SET p.x=COALESCE(m.x,d.x),p.y=COALESCE(m.y,d.y),p.z=COALESCE(m.z,d.z),
 p.world_id=0,p.interior_id=0
WHERE NOT EXISTS (SELECT 1 FROM schema_migrations WHERE version=32);
INSERT IGNORE INTO schema_migrations(version) VALUES(32);
COMMIT;

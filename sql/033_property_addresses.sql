-- Public-facing codes are independent of internal IDs. Retired entries remain reserved forever.
CREATE TABLE IF NOT EXISTS property_addresses (
 code SMALLINT UNSIGNED NOT NULL PRIMARY KEY,
 kind TINYINT UNSIGNED NOT NULL,
 entity_id INT UNSIGNED NOT NULL,
 UNIQUE KEY uq_property_entity(kind,entity_id),
 CHECK(code BETWEEN 1 AND 9999), CHECK(kind BETWEEN 1 AND 4), CHECK(entity_id>0)
) ENGINE=InnoDB;
START TRANSACTION;
-- MariaDB sequence engine supplies the complete four-digit space.
-- Randomize unused numbers once; preserve any previously assigned code.
INSERT INTO property_addresses(code,kind,entity_id)
SELECT free_codes.code,pending.kind,pending.entity_id
FROM (
 SELECT p.kind,p.entity_id,ROW_NUMBER() OVER (ORDER BY p.kind,p.entity_id) AS row_no
 FROM (
   SELECT 1 AS kind,id AS entity_id FROM houses
   UNION ALL SELECT 2,id FROM business_locations
   UNION ALL SELECT 3,slot+1 FROM public_service_points WHERE kind=0
   UNION ALL SELECT 4,slot+1 FROM public_service_points WHERE kind=1
 ) p LEFT JOIN property_addresses a ON a.kind=p.kind AND a.entity_id=p.entity_id
 WHERE a.code IS NULL
) pending LEFT JOIN (
 SELECT s.seq AS code,ROW_NUMBER() OVER (ORDER BY RAND()) AS row_no
 FROM seq_1_to_9999 s LEFT JOIN property_addresses a ON a.code=s.seq
 WHERE a.code IS NULL
) free_codes ON free_codes.row_no=pending.row_no;
INSERT IGNORE INTO schema_migrations(version) VALUES(33);
COMMIT;

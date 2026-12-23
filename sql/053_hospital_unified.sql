-- One-time reset of only the old separate EMS duty and depot placements.
-- Exterior entrance, internal exit, doors, character and EMS service data are preserved.
DELETE FROM hospital_points WHERE point_id IN (2,3) AND NOT EXISTS (SELECT 1 FROM schema_migrations WHERE version=53);
INSERT IGNORE INTO schema_migrations(version) VALUES(53);

-- Keep compatibility with the original health >= 250 constraint.
-- Logical RP damage is independent of the native fire protection reserve.
ALTER TABLE character_vehicles ADD COLUMN IF NOT EXISTS roleplay_health DOUBLE NULL CHECK(roleplay_health IS NULL OR roleplay_health BETWEEN 0 AND 1000);
UPDATE character_vehicles SET roleplay_health=health WHERE roleplay_health IS NULL;
ALTER TABLE character_medical ADD COLUMN IF NOT EXISTS wound_data VARCHAR(180) CHARACTER SET ascii NOT NULL DEFAULT '';
INSERT IGNORE INTO schema_migrations(version) VALUES(39);

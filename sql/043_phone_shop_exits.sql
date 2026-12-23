-- v0.46: share only an explicitly selected small JPEG profile thumbnail.
CREATE TABLE IF NOT EXISTS public_shop_exits (
 kind TINYINT UNSIGNED PRIMARY KEY,
 x FLOAT NOT NULL, y FLOAT NOT NULL, z FLOAT NOT NULL, angle FLOAT NOT NULL
);
ALTER TABLE phone_profiles ADD COLUMN IF NOT EXISTS profile_photo VARCHAR(1800) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT '';
-- The old test bio is hex-encoded; preserve all other players' bios.
UPDATE phone_profiles p JOIN characters c ON c.id=p.character_id
 SET p.social_bio='' WHERE c.character_name='Bugra_Akbas' AND (p.social_bio='64656e656d65' OR p.social_bio='deneme');
INSERT IGNORE INTO schema_migrations(version) VALUES (43);

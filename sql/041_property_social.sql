-- Preserve existing ownership, tills, posts and leases. Legacy stock is archived, not sold.
ALTER TABLE private_businesses
 ADD COLUMN IF NOT EXISTS locked TINYINT UNSIGNED NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS entry_fee INT UNSIGNED NOT NULL DEFAULT 100 CHECK(entry_fee BETWEEN 100 AND 500),
 ADD COLUMN IF NOT EXISTS entry_custom TINYINT UNSIGNED NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS entry_x FLOAT NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS entry_y FLOAT NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS entry_z FLOAT NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS entry_a FLOAT NOT NULL DEFAULT 0;
UPDATE business_locations SET preset=3 WHERE preset=0 AND enabled=1;
CREATE TABLE IF NOT EXISTS business_admissions (
 business_id INT NOT NULL, character_id INT NOT NULL, paid_at INT UNSIGNED NOT NULL,
 owner_id INT NOT NULL, PRIMARY KEY(business_id,character_id)
) ENGINE=InnoDB;
ALTER TABLE phone_profiles
 ADD COLUMN IF NOT EXISTS social_handle VARCHAR(20) CHARACTER SET ascii COLLATE ascii_general_ci NULL,
 ADD COLUMN IF NOT EXISTS social_bio VARCHAR(2240) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT '',
 ADD COLUMN IF NOT EXISTS social_avatar TINYINT UNSIGNED NULL,
 ADD COLUMN IF NOT EXISTS social_verified TINYINT UNSIGNED NOT NULL DEFAULT 0,
 ADD UNIQUE INDEX IF NOT EXISTS uq_social_handle(social_handle);
CREATE TABLE IF NOT EXISTS phone_social_follows (
 follower INT NOT NULL, followed INT NOT NULL,
 PRIMARY KEY(follower,followed), INDEX ix_social_followed(followed),
 FOREIGN KEY(follower) REFERENCES phone_profiles(character_id),
 FOREIGN KEY(followed) REFERENCES phone_profiles(character_id)
) ENGINE=InnoDB;
ALTER TABLE character_vehicles ADD COLUMN IF NOT EXISTS retired TINYINT UNSIGNED NOT NULL DEFAULT 0;
INSERT IGNORE INTO schema_migrations(version) VALUES (41);

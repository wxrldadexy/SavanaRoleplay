-- Preserve legacy thumbnails and all existing messages. HD is optional.
ALTER TABLE phone_messages ADD COLUMN IF NOT EXISTS image_hd MEDIUMTEXT CHARACTER SET ascii NULL;
ALTER TABLE phone_tweets ADD COLUMN IF NOT EXISTS image_hd MEDIUMTEXT CHARACTER SET ascii NULL;
INSERT IGNORE INTO schema_migrations(version) VALUES (47);

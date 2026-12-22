-- One-time opening grant, preserve prior balance and audit the credit.
ALTER TABLE phone_messages ADD COLUMN IF NOT EXISTS image_b64 VARCHAR(1800) CHARACTER SET ascii NOT NULL DEFAULT '',
 ADD COLUMN IF NOT EXISTS location_x FLOAT NULL, ADD COLUMN IF NOT EXISTS location_y FLOAT NULL, ADD COLUMN IF NOT EXISTS location_z FLOAT NULL;
ALTER TABLE phone_tweets ADD COLUMN IF NOT EXISTS image_b64 VARCHAR(1800) CHARACTER SET ascii NOT NULL DEFAULT '';
START TRANSACTION;
UPDATE city_budget SET balance=balance+1000000,collected=collected+1000000,
 last_source='opening_grant',last_actor=0,last_ref=0
 WHERE id=1 AND NOT EXISTS(SELECT 1 FROM schema_migrations WHERE version=45);
INSERT IGNORE INTO schema_migrations(version) VALUES(45);
COMMIT;

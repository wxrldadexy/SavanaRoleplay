-- 0 is a playable stock skin, but never an accessory. Preserve existing outfits.
-- Baslat.cmd runs all migrations on every start. Apply the DDL only once.
SET @savana_binco_19 = IF(
    EXISTS(SELECT 1 FROM schema_migrations WHERE version=19),
    'DO 0',
    'ALTER TABLE character_clothing DROP CONSTRAINT IF EXISTS chk_clothing_model, ADD CONSTRAINT chk_clothing_model CHECK ((category=0 AND model<=311) OR (category<>0 AND model>0))'
);
PREPARE savana_binco_upgrade FROM @savana_binco_19;
EXECUTE savana_binco_upgrade;
DEALLOCATE PREPARE savana_binco_upgrade;
INSERT IGNORE INTO schema_migrations(version) VALUES (19);

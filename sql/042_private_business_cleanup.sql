-- Private properties no longer trade products. Preserve historical values for rollback/audit.
-- New properties omit legacy product columns; government market tables are unchanged.
ALTER TABLE private_businesses ALTER COLUMN price SET DEFAULT 1;
ALTER TABLE business_locations ALTER COLUMN item_type SET DEFAULT 1;
INSERT IGNORE INTO schema_migrations(version) VALUES(42);

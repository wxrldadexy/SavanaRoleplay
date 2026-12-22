-- v0.47: remove manual shop exit overrides, retain fixed shop poses in Pawn.
DROP TABLE IF EXISTS public_shop_exits;
INSERT IGNORE INTO schema_migrations(version) VALUES (44);

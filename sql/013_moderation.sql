-- Account-level moderation, no change to operator-only administrator grants.
CREATE TABLE IF NOT EXISTS account_moderation (
 account_id INT PRIMARY KEY,
 ban_until INT NOT NULL DEFAULT 0,
 mute_until INT NOT NULL DEFAULT 0,
 FOREIGN KEY(account_id) REFERENCES accounts(id) ON DELETE CASCADE
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(13);

-- Administrators are granted only by the server operator, never by the game account.
CREATE TABLE IF NOT EXISTS account_admins (
 account_id INT PRIMARY KEY,
 admin_level TINYINT UNSIGNED NOT NULL,
 granted_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(account_id) REFERENCES accounts(id) ON DELETE CASCADE,
 CHECK(admin_level IN (1,2))
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS admin_actions (
 id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
 actor_account_id INT NOT NULL,
 target_character_id INT NOT NULL,
 action VARCHAR(24) CHARACTER SET ascii NOT NULL,
 amount INT NOT NULL DEFAULT 0,
 item_id TINYINT UNSIGNED NOT NULL DEFAULT 0,
 detail VARCHAR(128) CHARACTER SET ascii NOT NULL DEFAULT '',
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(actor_account_id) REFERENCES accounts(id),
 FOREIGN KEY(target_character_id) REFERENCES characters(id),
 KEY idx_admin_actions_actor(actor_account_id,created_at)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(10);

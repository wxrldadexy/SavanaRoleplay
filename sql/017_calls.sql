CREATE TABLE IF NOT EXISTS phone_calls (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
 caller_id INT NOT NULL, receiver_id INT NOT NULL,
 caller_number INT UNSIGNED NOT NULL, receiver_number INT UNSIGNED NOT NULL,
 status TINYINT UNSIGNED NOT NULL DEFAULT 0 CHECK(status<=6),
 created_at INT UNSIGNED NOT NULL, answered_at INT UNSIGNED NOT NULL DEFAULT 0, ended_at INT UNSIGNED NOT NULL DEFAULT 0,
 INDEX ix_call_caller(caller_id,id), INDEX ix_call_receiver(receiver_id,id),
 CONSTRAINT fk_call_caller FOREIGN KEY(caller_id) REFERENCES phone_profiles(character_id),
 CONSTRAINT fk_call_receiver FOREIGN KEY(receiver_id) REFERENCES phone_profiles(character_id)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES (17);

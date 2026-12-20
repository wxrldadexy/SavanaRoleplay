CREATE TABLE IF NOT EXISTS character_law (
 character_id INT NOT NULL PRIMARY KEY,
 wanted TINYINT UNSIGNED NOT NULL DEFAULT 0,
 jail_until INT UNSIGNED NOT NULL DEFAULT 0,
 FOREIGN KEY(character_id) REFERENCES characters(id),
 CHECK(wanted<=6)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS law_records (
 id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
 character_id INT NOT NULL,
 officer_id INT NOT NULL,
 action TINYINT UNSIGNED NOT NULL,
 points TINYINT UNSIGNED NOT NULL DEFAULT 0,
 jail_seconds INT UNSIGNED NOT NULL DEFAULT 0,
 reason VARCHAR(96) CHARACTER SET ascii NOT NULL,
 created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(character_id) REFERENCES characters(id),
 FOREIGN KEY(officer_id) REFERENCES characters(id),
 KEY idx_law_subject(character_id,id),
 CHECK(action BETWEEN 1 AND 3), CHECK(points<=6), CHECK(jail_seconds<=1800)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(27);

CREATE TABLE IF NOT EXISTS factions (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
 name VARCHAR(40) CHARACTER SET ascii COLLATE ascii_general_ci NOT NULL UNIQUE,
 kind TINYINT UNSIGNED NOT NULL,
 enabled TINYINT UNSIGNED NOT NULL DEFAULT 1,
 CHECK(kind IN (1,2)), CHECK(enabled IN (0,1))
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS faction_members (
 character_id INT NOT NULL PRIMARY KEY,
 faction_id INT NOT NULL,
 rank_no TINYINT UNSIGNED NOT NULL,
 joined_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(character_id) REFERENCES characters(id),
 FOREIGN KEY(faction_id) REFERENCES factions(id),
 KEY idx_faction_rank(faction_id,rank_no,character_id),
 CHECK(rank_no BETWEEN 1 AND 3)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS faction_audit (
 id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
 faction_id INT NOT NULL,
 actor_id INT NOT NULL,
 target_id INT NOT NULL,
 action VARCHAR(24) CHARACTER SET ascii NOT NULL,
 rank_no TINYINT UNSIGNED NOT NULL DEFAULT 0,
 created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(faction_id) REFERENCES factions(id),
 FOREIGN KEY(actor_id) REFERENCES characters(id),
 FOREIGN KEY(target_id) REFERENCES characters(id),
 KEY idx_faction_audit(faction_id,id)
) ENGINE=InnoDB;
INSERT IGNORE INTO factions(id,name,kind) VALUES(1,'Los Santos Police Department',2);
INSERT IGNORE INTO schema_migrations(version) VALUES(26);

-- v0.9.6: each physical key has a unique persistent instance ID.
CREATE TABLE IF NOT EXISTS house_key_items (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
 house_id INT NOT NULL, character_id INT NOT NULL,
 KEY idx_house_key_holder(character_id,house_id),
 FOREIGN KEY(house_id) REFERENCES houses(id),
 FOREIGN KEY(character_id) REFERENCES characters(id)
) ENGINE=InnoDB;
START TRANSACTION;
INSERT INTO house_key_items(house_id,character_id)
SELECT k.house_id,k.character_id FROM house_keys k JOIN houses h ON h.id=k.house_id
WHERE h.enabled=1 AND h.owner_id IS NOT NULL AND NOT EXISTS (SELECT 1 FROM schema_migrations WHERE version=14);
INSERT IGNORE INTO schema_migrations(version) VALUES(14);
COMMIT;

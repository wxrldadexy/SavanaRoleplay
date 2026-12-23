-- Additive persistent ground stacks, located by world/interior/position.
CREATE TABLE IF NOT EXISTS ground_inventory (
    id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
    item_id TINYINT UNSIGNED NOT NULL,
    quantity SMALLINT UNSIGNED NOT NULL,
    world_id INT NOT NULL,
    interior_id INT NOT NULL,
    x DOUBLE NOT NULL, y DOUBLE NOT NULL, z DOUBLE NOT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    KEY idx_ground_location (world_id,interior_id,x,y),
    CONSTRAINT chk_ground_item CHECK(item_id BETWEEN 1 AND 3),
    CONSTRAINT chk_ground_quantity CHECK(quantity BETWEEN 0 AND 100)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES (5);

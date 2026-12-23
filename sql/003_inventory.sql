-- Additive, per-character inventory. Zero stacks are retained to prevent starter refills.
CREATE TABLE IF NOT EXISTS character_inventory (
    character_id INT NOT NULL,
    item_id TINYINT UNSIGNED NOT NULL,
    quantity SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (character_id,item_id),
    CONSTRAINT fk_inventory_character FOREIGN KEY(character_id) REFERENCES characters(id),
    CONSTRAINT chk_inventory_item CHECK(item_id BETWEEN 1 AND 5),
    CONSTRAINT chk_inventory_quantity CHECK(quantity BETWEEN 0 AND 100)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES (3);

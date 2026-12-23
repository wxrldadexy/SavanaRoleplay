-- Additive persistence: remaining active-play seconds; no offline decay.
CREATE TABLE IF NOT EXISTS character_needs (
    character_id INT NOT NULL PRIMARY KEY,
    hunger_seconds INT UNSIGNED NOT NULL DEFAULT 18000,
    thirst_seconds INT UNSIGNED NOT NULL DEFAULT 12000,
    CONSTRAINT fk_needs_character FOREIGN KEY(character_id) REFERENCES characters(id),
    CONSTRAINT chk_needs_hunger CHECK(hunger_seconds <= 18000),
    CONSTRAINT chk_needs_thirst CHECK(thirst_seconds <= 12000)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES (6);

-- Personal wardrobe. characters.skin remains the free, permanent starting model.
-- NULL means owned but unworn. The unique key permits many NULLs and one 1.
CREATE TABLE IF NOT EXISTS character_clothing (
    character_id INT NOT NULL,
    category TINYINT UNSIGNED NOT NULL,
    model SMALLINT UNSIGNED NOT NULL,
    equipped TINYINT UNSIGNED NULL DEFAULT NULL,
    off_x FLOAT NOT NULL DEFAULT 0,
    off_y FLOAT NOT NULL DEFAULT 0,
    off_z FLOAT NOT NULL DEFAULT 0,
    rot_x FLOAT NOT NULL DEFAULT 0,
    rot_y FLOAT NOT NULL DEFAULT 0,
    rot_z FLOAT NOT NULL DEFAULT 0,
    -- Zero scales indicate that this model still uses its catalog defaults.
    scale_x FLOAT NOT NULL DEFAULT 0,
    scale_y FLOAT NOT NULL DEFAULT 0,
    scale_z FLOAT NOT NULL DEFAULT 0,
    PRIMARY KEY (character_id, category, model),
    UNIQUE KEY uq_clothing_worn (character_id, category, equipped),
    CONSTRAINT fk_clothing_character FOREIGN KEY (character_id) REFERENCES characters(id),
    CONSTRAINT chk_clothing_category CHECK (category BETWEEN 0 AND 5),
    CONSTRAINT chk_clothing_model CHECK (model > 0 AND (category <> 0 OR model <= 311)),
    CONSTRAINT chk_clothing_worn CHECK (equipped IS NULL OR equipped = 1)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES (18);

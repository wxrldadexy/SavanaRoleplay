CREATE TABLE IF NOT EXISTS character_animation_settings (
    character_id INT NOT NULL PRIMARY KEY,
    walk_style TINYINT UNSIGNED NOT NULL DEFAULT 0,
    CONSTRAINT fk_anim_settings_character FOREIGN KEY (character_id) REFERENCES characters(id),
    CONSTRAINT chk_anim_walk CHECK (walk_style BETWEEN 0 AND 6)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS character_animation_favorites (
    character_id INT NOT NULL,
    animation_id SMALLINT UNSIGNED NOT NULL,
    PRIMARY KEY (character_id, animation_id),
    CONSTRAINT fk_anim_favorites_character FOREIGN KEY (character_id) REFERENCES characters(id),
    CONSTRAINT chk_anim_id CHECK (animation_id > 0)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES (20);

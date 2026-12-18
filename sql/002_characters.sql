-- Additive migration; existing accounts and whitelist approvals are untouched.
CREATE TABLE IF NOT EXISTS characters (
    id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
    account_id INT NOT NULL,
    slot TINYINT UNSIGNED NOT NULL,
    character_name VARCHAR(24) CHARACTER SET ascii COLLATE ascii_general_ci NOT NULL UNIQUE,
    birth_date DATE NOT NULL,
    gender TINYINT UNSIGNED NOT NULL,
    nationality VARCHAR(32) NOT NULL,
    birthplace VARCHAR(40) NOT NULL,
    height_cm SMALLINT UNSIGNED NOT NULL,
    weight_kg SMALLINT UNSIGNED NOT NULL,
    hair VARCHAR(24) NOT NULL,
    eyes VARCHAR(24) NOT NULL,
    background VARCHAR(240) NOT NULL,
    skin SMALLINT UNSIGNED NOT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY uq_account_slot(account_id,slot),
    CONSTRAINT fk_character_account FOREIGN KEY(account_id) REFERENCES accounts(id),
    CONSTRAINT chk_slot CHECK(slot IN (1,2)),
    CONSTRAINT chk_gender CHECK(gender IN (0,1)),
    CONSTRAINT chk_height CHECK(height_cm BETWEEN 140 AND 210),
    CONSTRAINT chk_weight CHECK(weight_kg BETWEEN 45 AND 160),
    CONSTRAINT chk_skin CHECK(skin BETWEEN 1 AND 311)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
INSERT IGNORE INTO schema_migrations(version) VALUES (2);

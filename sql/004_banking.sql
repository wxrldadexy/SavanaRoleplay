-- Additive wallet migration. One authoritative row per playable character.
CREATE TABLE IF NOT EXISTS character_wallets (
    character_id INT NOT NULL PRIMARY KEY,
    cash INT UNSIGNED NOT NULL DEFAULT 250,
    bank INT UNSIGNED NOT NULL DEFAULT 1000,
    CONSTRAINT fk_wallet_character FOREIGN KEY(character_id) REFERENCES characters(id),
    CONSTRAINT chk_wallet_cash CHECK(cash <= 1000000),
    CONSTRAINT chk_wallet_bank CHECK(bank <= 1000000)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS wallet_transactions (
    id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    character_id INT NOT NULL,
    cash_delta INT NOT NULL,
    bank_delta INT NOT NULL,
    cash_after INT UNSIGNED NOT NULL,
    bank_after INT UNSIGNED NOT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    KEY idx_wallet_history (character_id,id),
    CONSTRAINT fk_transaction_character FOREIGN KEY(character_id) REFERENCES characters(id)
) ENGINE=InnoDB;
-- Same transaction as the balance change; app user cannot write audit rows directly.
CREATE TRIGGER IF NOT EXISTS trg_wallet_audit AFTER UPDATE ON character_wallets
FOR EACH ROW INSERT INTO wallet_transactions(character_id,cash_delta,bank_delta,cash_after,bank_after)
VALUES (NEW.character_id,CAST(NEW.cash AS SIGNED)-CAST(OLD.cash AS SIGNED),CAST(NEW.bank AS SIGNED)-CAST(OLD.bank AS SIGNED),NEW.cash,NEW.bank);
INSERT IGNORE INTO schema_migrations(version) VALUES (4);

-- Additive v0.24-v0.30 migration. Existing character, weapon and economy rows are preserved.
ALTER TABLE character_weapons ADD COLUMN IF NOT EXISTS storage_kind TINYINT UNSIGNED NOT NULL DEFAULT 0;
ALTER TABLE character_weapons ADD COLUMN IF NOT EXISTS storage_id INT NULL;
CREATE UNIQUE INDEX IF NOT EXISTS idx_weapon_storage ON character_weapons(storage_kind,storage_id);
CREATE TABLE IF NOT EXISTS weapon_history (
 id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
 serial_id INT NOT NULL, actor_id INT NOT NULL, target_id INT NOT NULL,
 action VARCHAR(20) CHARACTER SET ascii NOT NULL, storage_kind TINYINT UNSIGNED NOT NULL DEFAULT 0,
 storage_id INT NOT NULL DEFAULT 0, created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
 KEY idx_weapon_history(serial_id,id), KEY idx_weapon_actor(actor_id,id),
 FOREIGN KEY(actor_id) REFERENCES characters(id), FOREIGN KEY(target_id) REFERENCES characters(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS armory_storage (
 kind TINYINT UNSIGNED NOT NULL, storage_id INT NOT NULL, ammo SMALLINT UNSIGNED NOT NULL DEFAULT 0,
 PRIMARY KEY(kind,storage_id), CHECK(kind IN (1,2)), CHECK(ammo<=100)
) ENGINE=InnoDB;
-- Abstract, fictional game tokens. No real-world production recipes or resources.
CREATE TABLE IF NOT EXISTS rp_workshop (
 character_id INT PRIMARY KEY, supplies SMALLINT UNSIGNED NOT NULL DEFAULT 0,
 packages SMALLINT UNSIGNED NOT NULL DEFAULT 0, finish_at INT UNSIGNED NOT NULL DEFAULT 0,
 FOREIGN KEY(character_id) REFERENCES characters(id), CHECK(supplies<=20), CHECK(packages<=20)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS rp_workshop_ledger (
 id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY, character_id INT NOT NULL,
 operation TINYINT UNSIGNED NOT NULL, amount INT NOT NULL, created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(character_id) REFERENCES characters(id), KEY idx_workshop_history(character_id,id),
 CHECK(operation IN (1,2,3,4))
) ENGINE=InnoDB;
-- All Saints medical branch is a normal civilian faction with an explicit reserved ID/type mapping.
INSERT IGNORE INTO factions(name,kind) VALUES('All Saints Medical Services',1);
CREATE TABLE IF NOT EXISTS medical_assistance (
 id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY, patient_id INT NOT NULL, medic_id INT NOT NULL,
 created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP, KEY idx_medical_patient(patient_id,id),
 FOREIGN KEY(patient_id) REFERENCES characters(id), FOREIGN KEY(medic_id) REFERENCES characters(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS law_fines (
 id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY, character_id INT NOT NULL, officer_id INT NOT NULL,
 record_id BIGINT UNSIGNED NOT NULL UNIQUE, amount INT UNSIGNED NOT NULL, reason VARCHAR(96) CHARACTER SET ascii NOT NULL,
 created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP, CHECK(amount BETWEEN 1 AND 3000),
 KEY idx_fines_subject(character_id,id), FOREIGN KEY(record_id) REFERENCES law_records(id), FOREIGN KEY(character_id) REFERENCES characters(id), FOREIGN KEY(officer_id) REFERENCES characters(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS support_tickets (
 id INT AUTO_INCREMENT PRIMARY KEY, character_id INT NOT NULL, assigned_id INT NULL,
 status TINYINT UNSIGNED NOT NULL DEFAULT 0, body VARCHAR(320) CHARACTER SET ascii NOT NULL,
 resolution VARCHAR(320) CHARACTER SET ascii NOT NULL DEFAULT '',
 created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP, updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
 KEY idx_support_status(status,id), KEY idx_support_character(character_id,status,id),
 FOREIGN KEY(character_id) REFERENCES characters(id), FOREIGN KEY(assigned_id) REFERENCES characters(id),
 CHECK(status BETWEEN 0 AND 2)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(28);

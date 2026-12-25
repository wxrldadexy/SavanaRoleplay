CREATE TABLE IF NOT EXISTS ems_patient_records (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
 patient_id INT NOT NULL,
 created_by INT NOT NULL,
 updated_by INT NOT NULL,
 record_text VARCHAR(255) CHARACTER SET utf8mb4 NOT NULL DEFAULT '',
 created_at INT NOT NULL,
 updated_at INT NOT NULL,
 UNIQUE KEY uq_ems_patient(patient_id),
 FOREIGN KEY(patient_id) REFERENCES characters(id) ON DELETE CASCADE,
 FOREIGN KEY(created_by) REFERENCES characters(id) ON DELETE CASCADE,
 FOREIGN KEY(updated_by) REFERENCES characters(id) ON DELETE CASCADE
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(55);

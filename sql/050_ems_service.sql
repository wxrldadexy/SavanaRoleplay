-- EMS service records, configurable hourly salaries and persistent treatment billing.
CREATE TABLE IF NOT EXISTS ems_salary (
 rank_no TINYINT NOT NULL PRIMARY KEY, hourly INT NOT NULL,
 CHECK(rank_no BETWEEN 1 AND 9), CHECK(hourly BETWEEN 0 AND 5000)
) ENGINE=InnoDB;
INSERT IGNORE INTO ems_salary(rank_no,hourly) VALUES
 (1,300),(2,350),(3,400),(4,450),(5,500),(6,550),(7,600),(8,650),(9,700);
CREATE TABLE IF NOT EXISTS ems_staff (
 character_id INT NOT NULL PRIMARY KEY, specialty TINYINT NOT NULL DEFAULT 0,
 assignment TINYINT NOT NULL DEFAULT 0, warnings INT NOT NULL DEFAULT 0,
 trained_at INT NOT NULL DEFAULT 0,
 FOREIGN KEY(character_id) REFERENCES characters(id) ON DELETE CASCADE
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS ems_sessions (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY, character_id INT NOT NULL,
 rank_no TINYINT NOT NULL, hourly INT NOT NULL, started_at INT NOT NULL,
 ended_at INT NOT NULL DEFAULT 0, active_seconds INT NOT NULL DEFAULT 0,
 cases_done INT NOT NULL DEFAULT 0, earned INT NOT NULL DEFAULT 0, paid INT NOT NULL DEFAULT 0,
 KEY idx_ems_session_char(character_id,ended_at),
 FOREIGN KEY(character_id) REFERENCES characters(id) ON DELETE CASCADE
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS ems_treatments (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY, patient_id INT NOT NULL, medic_id INT NOT NULL,
 treatment TINYINT NOT NULL, fee INT NOT NULL, started_at INT NOT NULL,
 ends_at INT NOT NULL, finished_at INT NOT NULL DEFAULT 0, status TINYINT NOT NULL DEFAULT 0,
 KEY idx_ems_treatment_patient(patient_id,status,id),
 FOREIGN KEY(patient_id) REFERENCES characters(id) ON DELETE CASCADE,
 FOREIGN KEY(medic_id) REFERENCES characters(id) ON DELETE CASCADE
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS ems_events (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY, actor_id INT NOT NULL, target_id INT NOT NULL,
 kind TINYINT NOT NULL, value INT NOT NULL DEFAULT 0, detail VARCHAR(96) NOT NULL DEFAULT '',
 created_at INT NOT NULL, KEY idx_ems_event_target(target_id,id)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(50);

-- Fare is a player-to-player bank transfer; no state payout.
CREATE TABLE IF NOT EXISTS taxi_trips (
 id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
 driver_id INT NOT NULL,
 passenger_id INT NOT NULL,
 metres INT UNSIGNED NOT NULL,
 waiting_seconds INT UNSIGNED NOT NULL,
 fare INT UNSIGNED NOT NULL,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(driver_id) REFERENCES characters(id),
 FOREIGN KEY(passenger_id) REFERENCES characters(id),
 KEY idx_taxi_driver(driver_id,id),
 KEY idx_taxi_passenger(passenger_id,id),
 CHECK(driver_id<>passenger_id), CHECK(fare BETWEEN 10 AND 500)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(25);

-- Separate location/catalogue data from the existing business balances.
-- The original three IDs and all ownership, stock and cash rows are preserved.
CREATE TABLE IF NOT EXISTS business_locations (
 id INT NOT NULL PRIMARY KEY,
 name VARCHAR(40) CHARACTER SET ascii NOT NULL,
 item_type TINYINT UNSIGNED NOT NULL,
 preset TINYINT UNSIGNED NOT NULL DEFAULT 0,
 x FLOAT NOT NULL,
 y FLOAT NOT NULL,
 z FLOAT NOT NULL,
 angle FLOAT NOT NULL DEFAULT 0,
 enabled TINYINT UNSIGNED NOT NULL DEFAULT 1,
 FOREIGN KEY(id) REFERENCES private_businesses(id),
 KEY idx_business_enabled(enabled,id),
 CHECK(item_type BETWEEN 1 AND 3),
 CHECK(preset BETWEEN 0 AND 3),
 CHECK(enabled IN (0,1))
) ENGINE=InnoDB;
INSERT IGNORE INTO business_locations(id,name,item_type,preset,x,y,z) VALUES
 (1,'Idlewood Icecek',1,0,1826.0,-1871.0,13.55),
 (2,'Ganton Atistirmalik',2,0,2420.0,-1508.0,23.95),
 (3,'All Saints Malzeme',3,0,1197.0,-1325.0,13.55);
-- Cover each side of a conversation for recent-message grouping and bounded history.
CREATE INDEX IF NOT EXISTS ix_phone_sender_peer_id ON phone_messages(sender_id,receiver_id,id);
CREATE INDEX IF NOT EXISTS ix_phone_receiver_peer_id ON phone_messages(receiver_id,sender_id,id);
INSERT IGNORE INTO schema_migrations(version) VALUES(24);

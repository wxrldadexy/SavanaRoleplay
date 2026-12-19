-- One permanent line per character; handset remains inventory item 4. No SIM item.
CREATE TABLE IF NOT EXISTS phone_profiles (
 character_id INT NOT NULL PRIMARY KEY,
 number INT UNSIGNED NULL UNIQUE,
 silent TINYINT UNSIGNED NOT NULL DEFAULT 0 CHECK(silent<=1),
 powered TINYINT UNSIGNED NOT NULL DEFAULT 1 CHECK(powered<=1),
 theme TINYINT UNSIGNED NOT NULL DEFAULT 0 CHECK(theme<=1),
 wallpaper TINYINT UNSIGNED NOT NULL DEFAULT 0 CHECK(wallpaper<=2),
 CONSTRAINT fk_phone_character FOREIGN KEY(character_id) REFERENCES characters(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS phone_contacts (
 owner_id INT NOT NULL,
 number INT UNSIGNED NOT NULL,
 name_hex VARCHAR(256) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 PRIMARY KEY(owner_id,number),
 CONSTRAINT fk_phone_contact_owner FOREIGN KEY(owner_id) REFERENCES phone_profiles(character_id),
 CONSTRAINT fk_phone_contact_number FOREIGN KEY(number) REFERENCES phone_profiles(number)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS phone_messages (
 id INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
 sender_id INT NOT NULL, receiver_id INT NOT NULL,
 body_hex VARCHAR(1280) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 created_at INT UNSIGNED NOT NULL, read_at INT UNSIGNED NOT NULL DEFAULT 0,
 INDEX ix_phone_sender(sender_id,id), INDEX ix_phone_receiver(receiver_id,id),
 INDEX ix_phone_unread(receiver_id,read_at),
 CONSTRAINT fk_phone_sms_sender FOREIGN KEY(sender_id) REFERENCES phone_profiles(character_id),
 CONSTRAINT fk_phone_sms_receiver FOREIGN KEY(receiver_id) REFERENCES phone_profiles(character_id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS phone_transfers (
 id INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
 sender_id INT NOT NULL, receiver_id INT NOT NULL, amount INT UNSIGNED NOT NULL CHECK(amount>0),
 created_at INT UNSIGNED NOT NULL,
 INDEX ix_phone_bank_sender(sender_id,id), INDEX ix_phone_bank_receiver(receiver_id,id),
 CONSTRAINT fk_phone_transfer_sender FOREIGN KEY(sender_id) REFERENCES phone_profiles(character_id),
 CONSTRAINT fk_phone_transfer_receiver FOREIGN KEY(receiver_id) REFERENCES phone_profiles(character_id)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES (15);

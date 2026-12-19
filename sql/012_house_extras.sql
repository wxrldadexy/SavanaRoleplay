-- Additive garage and bounded furniture catalog, separate from property base.
CREATE TABLE IF NOT EXISTS house_garages (
 house_id INT NOT NULL PRIMARY KEY,x FLOAT NOT NULL,y FLOAT NOT NULL,z FLOAT NOT NULL,angle FLOAT NOT NULL,
 FOREIGN KEY(house_id) REFERENCES houses(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS house_furniture (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,house_id INT NOT NULL,model TINYINT UNSIGNED NOT NULL,
 x FLOAT NOT NULL,y FLOAT NOT NULL,z FLOAT NOT NULL,angle FLOAT NOT NULL,
 FOREIGN KEY(house_id) REFERENCES houses(id),CHECK(model BETWEEN 0 AND 2),
 KEY idx_house_furniture(house_id)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES(12);

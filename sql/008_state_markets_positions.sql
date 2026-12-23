-- State-operated markets; old local stock and tills are retained.
CREATE TABLE IF NOT EXISTS character_positions (
 character_id INT PRIMARY KEY,
 x DOUBLE NOT NULL, y DOUBLE NOT NULL, z DOUBLE NOT NULL,
 angle DOUBLE NOT NULL, world_id INT NOT NULL DEFAULT 0, interior_id INT NOT NULL DEFAULT 0,
 updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
 FOREIGN KEY(character_id) REFERENCES characters(id)
) ENGINE=InnoDB;
INSERT IGNORE INTO businesses(id,name) VALUES
(1,'Pershing Square Market'),
(2,'Idlewood Market'),
(3,'Commerce Market'),
(4,'Mulholland South Market'),
(5,'Mulholland North Market'),
(6,'Fort Carson Market'),
(7,'Whetstone Market'),
(8,'Old Venturas Strip Market'),
(9,'Redsands East Market'),
(10,'Roca Escalante Market'),
(11,'Starfish West Market'),
(12,'Emerald Isle Market'),
(13,'Creek Market'),
(14,'Starfish East Market');
UPDATE businesses SET owner_character_id=NULL WHERE id BETWEEN 1 AND 14;
UPDATE businesses SET name='Idlewood Market' WHERE id=2;
INSERT IGNORE INTO business_stock(business_id,item_id,price,quantity)
SELECT b.id,p.item_id,p.price,100 FROM businesses b CROSS JOIN (SELECT 1 AS item_id,2 AS price UNION ALL SELECT 2,8 UNION ALL SELECT 3,5) p WHERE b.id BETWEEN 1 AND 14;
INSERT IGNORE INTO schema_migrations(version) VALUES(8);

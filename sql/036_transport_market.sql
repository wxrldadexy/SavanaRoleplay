-- Police invoices and second-hand vehicle market.
ALTER TABLE character_bills ADD COLUMN IF NOT EXISTS reason VARCHAR(96) NOT NULL DEFAULT '',
 ADD COLUMN IF NOT EXISTS officer_id INT NOT NULL DEFAULT 0;
INSERT INTO character_bills(kind,asset_id,payer_id,due_at,amount,reason)
 SELECT 4,0,character_id,UNIX_TIMESTAMP(),debt,'Eski trafik borcu' FROM city_traffic WHERE debt>0
 AND NOT EXISTS (SELECT 1 FROM character_bills b WHERE b.kind=4 AND b.asset_id=0 AND b.payer_id=city_traffic.character_id)
 AND NOT EXISTS (SELECT 1 FROM schema_migrations WHERE version=36);
CREATE TABLE IF NOT EXISTS vehicle_market_sites (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,x DOUBLE NOT NULL,y DOUBLE NOT NULL,z DOUBLE NOT NULL,heading DOUBLE NOT NULL
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS vehicle_sale_listings (
 vehicle_id INT NOT NULL PRIMARY KEY,seller_id INT NOT NULL,price INT NOT NULL,expires_at INT NOT NULL,
 market_id INT NULL,bay INT NULL, UNIQUE KEY uq_sale_bay(market_id,bay),
 FOREIGN KEY(vehicle_id) REFERENCES character_vehicles(id) ON DELETE CASCADE,
 FOREIGN KEY(seller_id) REFERENCES characters(id), FOREIGN KEY(market_id) REFERENCES vehicle_market_sites(id),
 CHECK(price BETWEEN 100 AND 1000000)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS vehicle_sale_history (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,vehicle_id INT NOT NULL,seller_id INT NOT NULL,buyer_id INT NOT NULL,
 price INT NOT NULL,fee INT NOT NULL,sold_at INT NOT NULL
) ENGINE=InnoDB;
INSERT INTO vehicle_market_sites(x,y,z,heading) SELECT 1788,-1895,13.4,0 FROM DUAL
 WHERE NOT EXISTS(SELECT 1 FROM schema_migrations WHERE version=36);
INSERT IGNORE INTO schema_migrations(version) VALUES(36);

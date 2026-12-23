-- Persistent market, owner, stock and cash. Existing characters are untouched.
CREATE TABLE IF NOT EXISTS businesses (
 id INT PRIMARY KEY, name VARCHAR(48) NOT NULL,
 owner_character_id INT NULL, cash INT UNSIGNED NOT NULL DEFAULT 0,
 sale_price INT UNSIGNED NOT NULL DEFAULT 10000,
 CONSTRAINT fk_business_owner FOREIGN KEY(owner_character_id) REFERENCES characters(id),
 CONSTRAINT chk_business_cash CHECK(cash<=1000000),
 CONSTRAINT chk_business_price CHECK(sale_price BETWEEN 1 AND 1000000)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS business_stock (
 business_id INT NOT NULL, item_id TINYINT UNSIGNED NOT NULL,
 price INT UNSIGNED NOT NULL, quantity INT UNSIGNED NOT NULL DEFAULT 100,
 PRIMARY KEY(business_id,item_id),
 FOREIGN KEY(business_id) REFERENCES businesses(id),
 CHECK(item_id BETWEEN 1 AND 3), CHECK(price BETWEEN 1 AND 10000), CHECK(quantity<=1000)
) ENGINE=InnoDB;
INSERT IGNORE INTO businesses(id,name) VALUES(1,'Pershing Market'),(2,'Idlewood Market');
INSERT IGNORE INTO business_stock(business_id,item_id,price,quantity) VALUES
(1,1,2,100),(1,2,8,100),(1,3,5,100),(2,1,2,100),(2,2,8,100),(2,3,5,100);
INSERT IGNORE INTO schema_migrations(version) VALUES(7);

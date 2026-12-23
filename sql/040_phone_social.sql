-- Additive upgrade; existing phone ownership, contacts, messages and balances are unchanged.
ALTER TABLE phone_profiles
 ADD COLUMN IF NOT EXISTS airplane TINYINT UNSIGNED NOT NULL DEFAULT 0 CHECK(airplane<=1),
 ADD COLUMN IF NOT EXISTS avatar TINYINT UNSIGNED NOT NULL DEFAULT 0 CHECK(avatar<=3);
ALTER TABLE phone_contacts
 ADD COLUMN IF NOT EXISTS favorite TINYINT UNSIGNED NOT NULL DEFAULT 0 CHECK(favorite<=1);
CREATE TABLE IF NOT EXISTS phone_tweets (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
 author_id INT NOT NULL,
 body_hex VARCHAR(2240) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT '',
 media TINYINT UNSIGNED NOT NULL DEFAULT 0 CHECK(media<=6),
 created_at INT UNSIGNED NOT NULL,
 hidden_at INT UNSIGNED NOT NULL DEFAULT 0,
 hidden_by INT NOT NULL DEFAULT 0,
 INDEX ix_tweet_feed(hidden_at,id),
 INDEX ix_tweet_author(author_id,created_at),
 CONSTRAINT fk_tweet_author FOREIGN KEY(author_id) REFERENCES phone_profiles(character_id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS phone_tweet_likes (
 tweet_id INT NOT NULL, character_id INT NOT NULL,
 created_at INT UNSIGNED NOT NULL,
 PRIMARY KEY(tweet_id,character_id),
 CONSTRAINT fk_tweet_like_post FOREIGN KEY(tweet_id) REFERENCES phone_tweets(id),
 CONSTRAINT fk_tweet_like_author FOREIGN KEY(character_id) REFERENCES phone_profiles(character_id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS phone_tweet_comments (
 id INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
 tweet_id INT NOT NULL, author_id INT NOT NULL,
 body_hex VARCHAR(2240) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 created_at INT UNSIGNED NOT NULL,
 hidden_at INT UNSIGNED NOT NULL DEFAULT 0,
 hidden_by INT NOT NULL DEFAULT 0,
 INDEX ix_tweet_comments(tweet_id,hidden_at,id),
 INDEX ix_tweet_comment_author(author_id,created_at),
 CONSTRAINT fk_tweet_comment_post FOREIGN KEY(tweet_id) REFERENCES phone_tweets(id),
 CONSTRAINT fk_tweet_comment_author FOREIGN KEY(author_id) REFERENCES phone_profiles(character_id)
) ENGINE=InnoDB;
INSERT IGNORE INTO schema_migrations(version) VALUES (40);

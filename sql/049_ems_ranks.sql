-- MariaDB 11: extend rank storage; non-EMS rank limits remain server-enforced.
-- Keep the existing leaders of All Saints as chiefs. Run after a DB backup.
SET @ems_migration_done = (SELECT COUNT(*) FROM schema_migrations WHERE version=49);
SET @old_rank_constraint = (
    SELECT CONSTRAINT_NAME FROM information_schema.CHECK_CONSTRAINTS
    WHERE CONSTRAINT_SCHEMA=DATABASE() AND TABLE_NAME='faction_members'
      AND LOWER(CHECK_CLAUSE) LIKE '%rank_no%' AND LOWER(CHECK_CLAUSE) LIKE '%between%1%3%'
    LIMIT 1
);
SET @ems_sql = IF(@old_rank_constraint IS NULL,'SELECT 1',CONCAT('ALTER TABLE faction_members DROP CONSTRAINT `',REPLACE(@old_rank_constraint,'`','``'),'`'));
PREPARE ems_rank_stmt FROM @ems_sql;
EXECUTE ems_rank_stmt;
DEALLOCATE PREPARE ems_rank_stmt;
SET @new_rank_constraint = (SELECT COUNT(*) FROM information_schema.CHECK_CONSTRAINTS WHERE CONSTRAINT_SCHEMA=DATABASE() AND TABLE_NAME='faction_members' AND CONSTRAINT_NAME='chk_savana_ems_rank');
SET @ems_sql = IF(@new_rank_constraint>0,'SELECT 1','ALTER TABLE faction_members ADD CONSTRAINT chk_savana_ems_rank CHECK(rank_no BETWEEN 1 AND 9)');
PREPARE ems_rank_stmt FROM @ems_sql;
EXECUTE ems_rank_stmt;
DEALLOCATE PREPARE ems_rank_stmt;
UPDATE faction_members AS m JOIN factions AS f ON f.id=m.faction_id
SET m.rank_no=9 WHERE @ems_migration_done=0 AND f.name='All Saints Medical Services' AND f.kind=1 AND m.rank_no=3;
INSERT IGNORE INTO schema_migrations(version) VALUES(49);

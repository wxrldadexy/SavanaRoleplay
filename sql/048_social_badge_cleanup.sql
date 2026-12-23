-- Remove only the specified character's verification badge; preserve every other profile.
UPDATE phone_profiles p JOIN characters c ON c.id=p.character_id
 SET p.social_verified=0 WHERE c.character_name='Bugra_Akbas' AND p.social_verified<>0;
INSERT IGNORE INTO schema_migrations(version) VALUES (48);

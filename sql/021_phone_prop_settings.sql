-- Two server-wide poses, not per-player settings. Seed only missing rows.
CREATE TABLE IF NOT EXISTS phone_prop_settings (
    pose TINYINT UNSIGNED NOT NULL PRIMARY KEY,
    off_x FLOAT NOT NULL, off_y FLOAT NOT NULL, off_z FLOAT NOT NULL,
    rot_x FLOAT NOT NULL, rot_y FLOAT NOT NULL, rot_z FLOAT NOT NULL,
    scale_x FLOAT NOT NULL, scale_y FLOAT NOT NULL, scale_z FLOAT NOT NULL,
    CONSTRAINT chk_phone_prop_pose CHECK (pose IN (0,1)),
    CONSTRAINT chk_phone_prop_offsets CHECK (ABS(off_x)<=0.6 AND ABS(off_y)<=0.6 AND ABS(off_z)<=0.6),
    CONSTRAINT chk_phone_prop_rotation CHECK (ABS(rot_x)<=360 AND ABS(rot_y)<=360 AND ABS(rot_z)<=360),
    CONSTRAINT chk_phone_prop_scale CHECK (scale_x BETWEEN 0.5 AND 1.5 AND scale_y BETWEEN 0.5 AND 1.5 AND scale_z BETWEEN 0.5 AND 1.5)
) ENGINE=InnoDB;
INSERT IGNORE INTO phone_prop_settings(pose,off_x,off_y,off_z,rot_x,rot_y,rot_z,scale_x,scale_y,scale_z)
VALUES (0,0.075,0.025,0,0,90,90,1,1,1),(1,0.075,0.025,0,0,90,270,1,1,1);
INSERT IGNORE INTO schema_migrations(version) VALUES (21);

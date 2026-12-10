
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261211093000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261211093000');
-- Add your query below.

-- Soloroth: solo players can open Large Iron Bound Chests without a key or
-- Pick Lock. Lock 57 is the ordinary keyless Large Solid Chest opening path.
UPDATE `gameobject_template`
SET `flags` = `flags` & ~2, `data0` = 57
WHERE `entry` IN (74447, 75295, 75296, 75297);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;

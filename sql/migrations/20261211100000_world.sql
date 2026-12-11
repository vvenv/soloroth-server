
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261211100000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261211100000');
-- Add your query below.

-- Soloroth: dungeon keys are removed. Only the two entrance doors change;
-- interior event/lever doors deliberately sharing lock 299 keep their logic.
UPDATE `gameobject_template`
SET `flags` = `flags` & ~2, `data1` = 0
WHERE `entry` IN (101850, 101851) AND `type` = 0 AND `data1` = 299;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;

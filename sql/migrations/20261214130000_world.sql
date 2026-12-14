
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261214130000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261214130000');
-- Add your query below.

-- Shorten every playable level by 10%; preserve the level-60 XP-bar value.
UPDATE `player_xp_for_level`
SET `xp_for_next_level` = ROUND(`xp_for_next_level` * 0.9)
WHERE `lvl` BETWEEN 1 AND 59;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;

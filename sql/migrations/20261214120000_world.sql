
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261214120000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261214120000');
-- Add your query below.

-- Solo play has no quest XP, so soften the late-level grind while keeping
-- the original curve through level 30 and tapering to 25% less at level 59.
UPDATE `player_xp_for_level`
SET `xp_for_next_level` = ROUND(`xp_for_next_level` * (1 - 0.25 * (`lvl` - 30) / 29))
WHERE `lvl` BETWEEN 30 AND 59;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;

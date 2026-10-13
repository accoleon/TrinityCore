-- Item 475: a passive spell (Skyriding Basics) cast during Player::LoadFromDB before _LoadTraits created a second
-- generic trait config on the relog after the first. Keep the lowest traitConfigId per (guid, traitSystemId, variationId).
DELETE e FROM `character_trait_entry` e
JOIN `character_trait_config` c ON c.`guid` = e.`guid` AND c.`traitConfigId` = e.`traitConfigId`
JOIN `character_trait_config` k ON k.`guid` = c.`guid` AND k.`type` = 3 AND k.`traitSystemId` = c.`traitSystemId` AND k.`variationId` = c.`variationId` AND k.`traitConfigId` < c.`traitConfigId`
WHERE c.`type` = 3;

DELETE c FROM `character_trait_config` c
JOIN `character_trait_config` k ON k.`guid` = c.`guid` AND k.`type` = 3 AND k.`traitSystemId` = c.`traitSystemId` AND k.`variationId` = c.`variationId` AND k.`traitConfigId` < c.`traitConfigId`
WHERE c.`type` = 3;

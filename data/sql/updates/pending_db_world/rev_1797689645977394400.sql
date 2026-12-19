-- Shrink 43350: Scarlet Ivy carries it (creature_template_addon) but AC's row has no effect; every sniffed ivy has Scale 0.5 with it
UPDATE `spell_dbc` SET `Effect_1`=6, `EffectDieSides_1`=1, `EffectBasePoints_1`=-51, `ImplicitTargetA_1`=1, `EffectAura_1`=61 WHERE `ID`=43350; -- Shrink

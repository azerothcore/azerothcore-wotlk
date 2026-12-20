-- Spiritual Insight whispers are spoken by Toalu'u the Mystic
DELETE FROM `creature_text` WHERE `CreatureID` IN (26594, 26595);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(26595,0,0,'You\'ve successfully freed your spirit! You can serve as my eyes. Together we\'ll get to the bottom of this.',15,0,100,0,0,0,25811,0,'Toalu\'u the Mystic'),
(26595,1,0,'You\'re coming up on the village now. Keep your eyes peeled.',15,0,100,0,0,0,25813,0,'Toalu\'u the Mystic'),
(26595,2,0,'What\'s happened to the lake bed? Strange power is pouring out of it.',15,0,100,0,0,0,25815,0,'Toalu\'u the Mystic'),
(26595,3,0,'No... no! My people are all dead spirits or deranged!',15,0,100,0,0,0,25817,0,'Toalu\'u the Mystic'),
(26595,4,0,'Elder Mana\'loa, the statue there, sees you. This is a good sign!',15,0,100,0,0,0,25818,0,'Toalu\'u the Mystic'),
(26595,5,0,'Come back, $N. If you\'re out of your body for too long, you run the risk of not being able to return. We have much to discuss.',15,0,100,0,0,0,25819,0,'Toalu\'u the Mystic');

DELETE FROM `creature_text_locale` WHERE `CreatureID` IN (26594, 26595);
INSERT INTO `creature_text_locale` (`CreatureID`, `GroupID`, `ID`, `Locale`, `Text`) VALUES
(26595,0,0,'zhCN','你成功释放了你的灵魂！现在你可以充当我的眼睛了。让我们找出真相。'),
(26595,1,0,'zhCN','你已经到了村子上方！睁大你的眼睛。'),
(26595,2,0,'zhCN','湖床上发生了什么事？有奇怪的能量从那里涌出。'),
(26595,3,0,'zhCN','不……不！我的组人要么变成了亡魂，要么丧失了心智！'),
(26595,4,0,'zhCN','那是长者玛纳洛的雕像。它注视着你，这是个好兆头！'),
(26595,5,0,'zhCN','回来吧，$N。如果你的灵魂离开肉体太久的话，可能会回不来的。我们需要好好谈一谈。'),
(26595,0,0,'koKR','영혼을 무사히 분리하셨군요! 그럼 이제 제 눈이 되어 주어야겠습니다. 함께 깊숙한 곳까지 들어가지요.'),
(26595,1,0,'koKR','마을에 거의 다 왔군요. 주위를 잘 살펴보십시오.'),
(26595,2,0,'koKR','호수 바닥이 어떻게 된 거지요? 이상한 힘이 흘러나오고 있는데요.'),
(26595,3,0,'koKR','안 돼... 안 돼! 내 동족이 모두 죽거나 미쳐버리다니!'),
(26595,4,0,'koKR','저쪽에 있는 조각상, 장로 마나로아가 당신을 보고 있군요. 이건 좋은 징조입니다!'),
(26595,5,0,'koKR','돌아와, $N. 몸에서 너무 오래 벗어나 있으면 다시 돌아오지 못할 수도 있어. 할 이야기가 많다.');

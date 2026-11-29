// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#ifndef CONFIG_CUSTOM_DEFINES_PRE_HPP
#define CONFIG_CUSTOM_DEFINES_PRE_HPP

/**
 * rAthena configuration file (http://rathena.org)
 * For detailed guidance on these check http://rathena.org/wiki/SRC/config/
 **/
//#define PACKET_OBFUSCATION_KEY1 0x22677205
//#define PACKET_OBFUSCATION_KEY2 0x5C847779
//#define PACKET_OBFUSCATION_KEY3 0x4C8F19FA
//#define PACKETVER 20180620
#define PACKETVER 20250716

#define INVENTORY_BASE_SIZE 200
// [Stingor] Aucune extension de sac : le client ne la demande pas, et les objets
// qui la paient ne sont pas dans la base. Sa valeur d'usine réserverait cent
// cases que personne ne peut ouvrir.
#define INVENTORY_EXPANSION_SIZE 0
// [Stingor] Le sac de quête : les cases qui suivent le sac ordinaire, où ne se
// rangent que les objets marqués `Flags: QuestItem` (voir mmo.hpp).
#define QUEST_INVENTORY_SIZE 400
#define MAX_INVENTORY ( INVENTORY_BASE_SIZE + INVENTORY_EXPANSION_SIZE + QUEST_INVENTORY_SIZE )
#define MAX_CART 200
#define MAX_CHARS 45

#endif /* CONFIG_CUSTOM_DEFINES_PRE_HPP */

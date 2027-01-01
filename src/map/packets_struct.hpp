// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// Copyright (c) Hercules Dev Team - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#ifndef MAP_PACKETS_STRUCT_HPP
#define MAP_PACKETS_STRUCT_HPP

#include <common/cbasetypes.hpp>
#include <common/mmo.hpp>

/**
 *
 **/
enum packet_headers {
	banking_withdraw_ackType = 0x9aa,
	banking_deposit_ackType = 0x9a8,
	banking_checkType = 0x9a6,
	cart_additem_ackType = 0x12c,
	sc_notickType = 0x196,
#if PACKETVER < 4
	idle_unitType = 0x78,
#elif PACKETVER < 7
	idle_unitType = 0x1d8,
#elif PACKETVER < 20080102
	idle_unitType = 0x22a,
#elif PACKETVER < 20091103
	idle_unitType = 0x2ee,
#elif PACKETVER < 20101124
	idle_unitType = 0x7f9,
#elif PACKETVER < 20120221
	idle_unitType = 0x857,
#elif PACKETVER < 20131223
	idle_unitType = 0x915,
#elif PACKETVER < 20150513
	idle_unitType = 0x9dd,
#else
	idle_unitType = 0x9ff,
#endif
#if PACKETVER >= 20120618
	status_changeType = 0x983,
#elif PACKETVER >= 20090121
	status_changeType = 0x43f,
#else
	status_changeType = sc_notickType,/* 0x196 */
#endif
	status_change2Type = 0x43f,
	status_change_endType = 0x196,
#if PACKETVER < 20091103
	spawn_unit2Type = 0x7c,
	idle_unit2Type = 0x78,
#endif
#if PACKETVER < 20071113
	damageType = 0x8a,
#elif PACKETVER < 20131223
	damageType = 0x2e1,
#else
	damageType = 0x8c8,
#endif
#if PACKETVER < 4
	spawn_unitType = 0x79,
#elif PACKETVER < 7
	spawn_unitType = 0x1d9,
#elif PACKETVER < 20080102
	spawn_unitType = 0x22b,
#elif PACKETVER < 20091103
	spawn_unitType = 0x2ed,
#elif PACKETVER < 20101124
	spawn_unitType = 0x7f8,
#elif PACKETVER < 20120221
	spawn_unitType = 0x858,
#elif PACKETVER < 20131223
	spawn_unitType = 0x90f,
#elif PACKETVER < 20150513
	spawn_unitType = 0x9dc,
#else
	spawn_unitType = 0x9fe,
#endif
#if PACKETVER < 20080102
	authokType = 0x73,
#elif PACKETVER < 20141022
	authokType = 0x2eb,
// Some clients smaller than 20160330 cant be tested [4144]
#elif PACKETVER < 20160330
	authokType = 0xa18,
#else
	authokType = 0x2eb,
#endif
	script_clearType = 0x8d6,
	package_item_announceType = 0x7fd,
	item_drop_announceType = 0x7fd,
#if PACKETVER < 4
	unit_walkingType = 0x7b,
#elif PACKETVER < 7
	unit_walkingType = 0x1da,
#elif PACKETVER < 20080102
	unit_walkingType = 0x22c,
#elif PACKETVER < 20091103
	unit_walkingType = 0x2ec,
#elif PACKETVER < 20101124
	unit_walkingType = 0x7f7,
#elif PACKETVER < 20120221
	unit_walkingType = 0x856,
#elif PACKETVER < 20131223
	unit_walkingType = 0x914,
#elif PACKETVER < 20150513
	unit_walkingType = 0x9db,
#else
	unit_walkingType = 0x9fd,
#endif
	bgqueue_ackType = 0x8d8,
	bgqueue_notice_deleteType = 0x8db,
	bgqueue_registerType = 0x8d7,
	bgqueue_updateinfoType = 0x8d9,
	bgqueue_checkstateType = 0x90a,
	bgqueue_revokereqType = 0x8da,
	bgqueue_battlebeginackType = 0x8e0,
	bgqueue_notify_entryType = 0x8d9,
	bgqueue_battlebeginsType = 0x8df,
	notify_bounditemType = 0x2d3,
#if PACKETVER < 20110718
	skill_entryType = 0x11f,
#elif PACKETVER < 20121212
	skill_entryType = 0x8c7,
#elif PACKETVER < 20130731
	skill_entryType = 0x99f,
#else
	skill_entryType = 0x9ca,
#endif
	graffiti_entryType = 0x1c9,
#if defined(PACKETVER_ZERO) || PACKETVER >= 20180418
	dropflooritemType = 0xadd,
#elif PACKETVER > 20130000 /* not sure date */
	dropflooritemType = 0x84b,
#else
	dropflooritemType = 0x9e,
#endif
#if PACKETVER_RE_NUM >= 20180912 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
	inventorylistnormalType = 0xb09,
#elif PACKETVER >= 20120925
	inventorylistnormalType = 0x991,
#elif PACKETVER >= 20080102
	inventorylistnormalType = 0x2e8,
#elif PACKETVER >= 20071002
	inventorylistnormalType = 0x1ee,
#else
	inventorylistnormalType = 0xa3,
#endif
#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
	inventorylistequipType = 0xb39,
#elif PACKETVER_MAIN_NUM >= 20181002 || PACKETVER_RE_NUM >= 20180912 || PACKETVER_ZERO_NUM >= 20180919
	inventorylistequipType = 0xb0a,
#elif PACKETVER >= 20150226
	inventorylistequipType = 0xa0d,
#elif PACKETVER >= 20120925
	inventorylistequipType = 0x992,
#elif PACKETVER >= 20080102
	inventorylistequipType = 0x2d0,
#elif PACKETVER >= 20071002
	inventorylistequipType = 0x295,
#else
	inventorylistequipType = 0xa4,
#endif
#if PACKETVER_RE_NUM >= 20180829 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
	storageListNormalType = 0xb09,
#elif PACKETVER >= 20120925
	storageListNormalType = 0x995,
#elif PACKETVER >= 20080102
	storageListNormalType = 0x2ea,
#elif PACKETVER >= 20071002
	storageListNormalType = 0x295,
#else
	storageListNormalType = 0xa5,
#endif
#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
	storageListEquipType = 0xb39,
#elif PACKETVER_MAIN_NUM >= 20181002 || PACKETVER_RE_NUM >= 20180829 || PACKETVER_ZERO_NUM >= 20180919
	storageListEquipType = 0xb0a,
#elif PACKETVER >= 20150226
	storageListEquipType = 0xa10,
#elif PACKETVER >= 20120925
	storageListEquipType = 0x996,
#elif PACKETVER >= 20080102
	storageListEquipType = 0x2d1,
#elif PACKETVER >= 20071002
	storageListEquipType = 0x296,
#else
	storageListEquipType = 0xa6,
#endif
#if PACKETVER_RE_NUM >= 20180829 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
	cartlistnormalType = 0xb09,
#elif PACKETVER >= 20120925
	cartlistnormalType = 0x993,
#elif PACKETVER >= 20080102
	cartlistnormalType = 0x2e9,
#elif PACKETVER >= 20071002
	cartlistnormalType = 0x1ef,
#else
	cartlistnormalType = 0x123,
#endif
#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
	cartlistequipType = 0xb39,
#elif PACKETVER_MAIN_NUM >= 20181002 || PACKETVER_RE_NUM >= 20180829 || PACKETVER_ZERO_NUM >= 20180919
	cartlistequipType = 0xb0a,
#elif PACKETVER >= 20150226
	cartlistequipType = 0xa0f,
#elif PACKETVER >= 20120925
	cartlistequipType = 0x994,
#elif PACKETVER >= 20080102
	cartlistequipType = 0x2d2,
#elif PACKETVER >= 20071002
	cartlistequipType = 0x297,
#else
	cartlistequipType = 0x122,
#endif
	openvendingType = 0x136,
#if PACKETVER >= 20120925
	equipitemType = 0x998,
#else
	equipitemType = 0xa9,
#endif
#if PACKETVER >= 20120925
	unequipitemackType = 0x99a,
#else
	unequipitemackType = 0xac,
#endif
	notifybindonequip = 0x2d3,
	monsterhpType = 0x977,
	maptypeproperty2Type = 0x99b,
#if PACKETVER >= 20131223  // version probably can be 20131030 [4144]
	wisendType = 0x9df,
#else
	wisendType = 0x98,
#endif
	partyleaderchangedType = 0x7fc,
	rouletteinfoackType = 0xa1c,
	roulettgenerateackType = 0xa20,
	roulettercvitemackType = 0xa22,
#if PACKETVER >= 20141016
	achievementListType = 0xa23,
	achievementUpdateType = 0xa24,
	achievementRewardAckType = 0xa26,
#endif // PACKETVER >= 20141016
#if PACKETVER_ZERO_NUM >= 20181010 || PACKETVER >= 20181017
	questListType = 0xaff, ///< ZC_ALL_QUEST_LIST4
#elif PACKETVER >= 20150513  // [4144] 0x09f8 handling in client from 2014-10-29aRagexe and 2014-03-26cRagexeRE
	questListType = 0x9f8, ///< ZC_ALL_QUEST_LIST3
#elif PACKETVER >= 20141022
	questListType = 0x97a, ///< ZC_ALL_QUEST_LIST2
#else // PACKETVER < 20141022
	questListType = 0x2b1, ///< ZC_ALL_QUEST_LIST
#endif // PACKETVER >= 20141022
	/* Rodex */
	rodexicon = 0x09E7,
	rodexwriteresult = 0x09ED,
	rodexnextpage = 0x09F0,
	rodexgetzeny = 0x09F2,
	rodexgetitem = 0x09F4,
	rodexdelete = 0x09F6,
	rodexremoveitem = 0x0A07,
	rodexopenwrite = 0x0A12,
#if PACKETVER < 20160601
	rodexmailList = 0x09F0,
#elif PACKETVER < 20170419
	rodexmailList = 0x0A7D,
#else // PACKETVER >= 20170419
	rodexmailList = 0x0Ac2,
#endif
#if PACKETVER >= 20151223
	skillscale = 0xA41,
#endif
#if PACKETVER >= 20130821
	progressbarunit = 0x09D1,
#endif
#if PACKETVER >= 20171207
	partymemberinfo = 0x0ae4,
	partyinfo = 0x0ae5,
#elif PACKETVER_MAIN_NUM >= 20170524 || PACKETVER_RE_NUM >= 20170502 || defined(PACKETVER_ZERO)
	partymemberinfo = 0x0a43,
	partyinfo = 0x0a44,
#else
	partymemberinfo = 0x01e9,
	partyinfo = 0x00fb,
#endif
#if PACKETVER >= 20120716
	clanOnlineCount = 0x0988, ///< ZC_NOTIFY_CLAN_CONNECTINFO
	clanLeave = 0x0989, ///< ZC_ACK_CLAN_LEAVE
	clanMessage = 0x098E, ///< ZC_NOTIFY_CLAN_CHAT
#endif
#if PACKETVER_ZERO_NUM >= 20181010 || PACKETVER >= 20181017
	questAddType = 0xb0c,
#elif PACKETVER >= 20150513 // [4144] 0x09f9 handled in client from 2014-10-29aRagexe and 2014-03-26cRagexeRE
	questAddType = 0x9f9,
#else
	questAddType = 0x2b3,
#endif // PACKETVER < 20150513
#if PACKETVER_ZERO_NUM >= 20181010 || PACKETVER >= 20181017
	questUpdateType = 0xafe,
#elif PACKETVER >= 20150513
	questUpdateType = 0x9fa,
#else
	questUpdateType = 0x2b5,
#endif // PACKETVER < 20150513
	questUpdateType2 = 0x8fe,
#if PACKETVER >= 20180627
	authError = 0xb02,
#elif PACKETVER >= 20101123
	authError = 0x83e,
#else
	authError = 0x6a,
#endif
#if PACKETVER >= 3
	useItemAckType = 0x1c8,
#else
	useItemAckType = 0xa8,
#endif
#if PACKETVER >= 4
	sendLookType = 0x1d7,
#else
	sendLookType = 0xc3,
#endif
#if PACKETVER >= 20141016
	buyingStoreUpdateItemType = 0x9e6,
#else
	buyingStoreUpdateItemType = 0x81b,
#endif
	reqName = 0x95,
#if PACKETVER_MAIN_NUM >= 20170502 || PACKETVER_RE_NUM >= 20170419 || defined(PACKETVER_ZERO)
	skilWarpPointType = 0xabe,
#else
	skilWarpPointType = 0x11c,
#endif
#if PACKETVER_MAIN_NUM >= 20161019 || PACKETVER_RE_NUM >= 20160921 || defined(PACKETVER_ZERO)
	guildExpulsion = 0xa82,
#elif PACKETVER >= 20100803
	guildExpulsion = 0x839,
#else
	guildExpulsion = 0x15c,
#endif
#if PACKETVER_MAIN_NUM >= 20161019 || PACKETVER_RE_NUM >= 20160921 || defined(PACKETVER_ZERO)
	guildLeave = 0xa83,
#else
	guildLeave = 0x15a,
#endif
};

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
DEFINE_PACKET_ID(ZC_PAR_4JOB_CHANGE, 0x0b25);
#endif  // PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024

#if !defined(sun) && (!defined(__NETBSD__) || __NetBSD_Version__ >= 600000000) // NetBSD 5 and Solaris don't like pragma pack but accept the packed attribute
#pragma pack(push, 1)
#endif // not NetBSD < 6 / Solaris

struct PACKET_ZC_PAR_CHANGE {
	int16 PacketType;
	uint16 varID;
	int32 count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PAR_CHANGE, 0x00b0);

struct PACKET_ZC_LONGPAR_CHANGE {
	int16 PacketType;
	uint16 varID;
	int32 amount;
} __attribute__((packed));
DEFINE_PACKET_ID(ZC_LONGPAR_CHANGE, 0x00b1);

struct PACKET_ZC_STATUS_CHANGE {
	int16 PacketType;
	uint16 statusID;
	uint8 value;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_STATUS_CHANGE, 0x00be);

struct PACKET_ZC_NOTIFY_CARTITEM_COUNTINFO {
	int16 PacketType;
	int16 curCount;
	int16 maxCount;
	int32 curWeight;
	int32 maxWeight;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_CARTITEM_COUNTINFO, 0x0121);

struct PACKET_ZC_ATTACK_RANGE {
	int16 PacketType;
	int16 currentAttRange;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ATTACK_RANGE, 0x013a);

struct PACKET_ZC_COUPLESTATUS {
	int16 PacketType;
	uint32 statusType;
	int32 defaultStatus;
	int32 plusStatus;
} __attribute__((packed));
DEFINE_PACKET_ID(ZC_COUPLESTATUS, 0x0141);

#if PACKETVER_MAIN_NUM >= 20170906 || PACKETVER_RE_NUM >= 20170830 || defined(PACKETVER_ZERO)
struct PACKET_ZC_LONGLONGPAR_CHANGE {
	int16 PacketType;
	uint16 varID;
	int64 amount;
} __attribute__((packed));
DEFINE_PACKET_ID(ZC_LONGLONGPAR_CHANGE, 0x0acb);
#endif  // PACKETVER_MAIN_NUM >= 20170906 || PACKETVER_RE_NUM >= 20170830 || defined(PACKETVER_ZERO)

/**
 * structs for data
 */
struct EQUIPSLOTINFO {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 card[4];
#else
	uint16 card[4];
#endif
} __attribute__((packed));

struct NORMALITEM_INFO {
	int16 index;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 ITID;
#else
	uint16 ITID;
#endif
	uint8 type;
#if PACKETVER < 20120925
	uint8 IsIdentified;
#endif
	int32 count; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
#if PACKETVER >= 20120925
	uint32 WearState;
#else
	uint16 WearState;
#endif
#if PACKETVER >= 5
	struct EQUIPSLOTINFO slot;
#endif
#if PACKETVER >= 20080102
	int32 HireExpireDate;
#endif
#if PACKETVER >= 20120925
	struct {
		uint8 IsIdentified : 1;
		uint8 PlaceETCTab : 1;
		uint8 SpareBits : 6;
	} Flag;
#endif
} __attribute__((packed));

struct ItemOptions {
	int16 index;
	int16 value;
	uint8 param;
} __attribute__((packed));

// TODO split struct inside blocks of #if/#elif
struct EQUIPITEM_INFO {
	int16 index;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 ITID;
#else
	uint16 ITID;
#endif
	uint8 type;
#if PACKETVER < 20120925
	uint8 IsIdentified;
#endif
#if PACKETVER >= 20120925
	uint32 location;
	uint32 WearState;
#else
	uint16 location;
	uint16 WearState;
#endif
#if PACKETVER < 20120925
	uint8 IsDamaged;
#endif
#if !(PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024)
	uint8 RefiningLevel;
#endif  // !(PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024)
	struct EQUIPSLOTINFO slot;
#if PACKETVER >= 20071002
	int32 HireExpireDate;
#endif
#if PACKETVER >= 20080102
	uint16 bindOnEquipType;
#endif
#if PACKETVER >= 20100629
	uint16 wItemSpriteNumber;
#endif
#if PACKETVER >= 20150226
	uint8 option_count;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
#endif
#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
	uint8 RefiningLevel;
	uint8 grade;
#endif  // PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
#if PACKETVER >= 20120925
	struct {
		uint8 IsIdentified : 1;
		uint8 IsDamaged : 1;
		uint8 PlaceETCTab : 1;
		uint8 SpareBits : 5;
	} Flag;
#endif
} __attribute__((packed));

struct packet_authok {
	int16 PacketType;
	uint32 startTime;
	uint8 PosDir[3];
	uint8 xSize;
	uint8 ySize;
#if PACKETVER >= 20080102
	int16 font;
#endif
// Some clients smaller than 20160330 cant be tested [4144]
#if PACKETVER >= 20141022 && PACKETVER < 20160330
	uint8 sex;
#endif
} __attribute__((packed));

struct packet_monster_hp {
	int16 PacketType;
	uint32 GID;
	int32 HP;
	int32 MaxHP;
} __attribute__((packed));

struct packet_sc_notick {
	int16 PacketType;
	int16 index;
	uint32 AID;
	uint8 state;
} __attribute__((packed));

// TODO put struct under #ifdef/#elif
// [4144] dates unconfirmed
struct PACKET_ZC_ITEM_PICKUP_ACK {
	int16 PacketType;
	uint16 Index;
	int32 count; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 nameid;
#else
	uint16 nameid;
#endif
	uint8 IsIdentified;
	uint8 IsDamaged;
#if !(PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024)
	uint8 refiningLevel;
#endif  // !(PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024)
	struct EQUIPSLOTINFO slot;
#if PACKETVER >= 20120925
	uint32 location;
#else
	uint16 location;
#endif
	uint8 type;
	uint8 result;
#if PACKETVER >= 20061218
	int32 HireExpireDate;
#endif
#if PACKETVER >= 20071002
	uint16 bindOnEquipType;
#endif
#if PACKETVER >= 20150226
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
#endif
#if PACKETVER >= 20160921
	uint8 favorite;
	uint16 look;
#endif
#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
	uint8 refiningLevel;
	uint8 grade;
#endif  // PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
DEFINE_PACKET_HEADER(ZC_ITEM_PICKUP_ACK, 0x0b41);
#elif PACKETVER >= 20160921
DEFINE_PACKET_HEADER(ZC_ITEM_PICKUP_ACK, 0x0a37);
#elif PACKETVER >= 20150226
DEFINE_PACKET_HEADER(ZC_ITEM_PICKUP_ACK, 0x0a0c);
#elif PACKETVER >= 20120925
DEFINE_PACKET_HEADER(ZC_ITEM_PICKUP_ACK, 0x0990);
#elif PACKETVER >= 20071002
DEFINE_PACKET_HEADER(ZC_ITEM_PICKUP_ACK, 0x02d4);
#elif PACKETVER >= 20061218
DEFINE_PACKET_HEADER(ZC_ITEM_PICKUP_ACK, 0x029a);
#else
DEFINE_PACKET_HEADER(ZC_ITEM_PICKUP_ACK, 0x00a0);
#endif

struct packet_dropflooritem {
	int16 PacketType;
	uint32 ITAID;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 ITID;
#else
	uint16 ITID;
#endif
#if PACKETVER >= 20130000 /* not sure date */
	uint16 type;
#endif
	uint8 IsIdentified;
	int16 xPos;
	int16 yPos;
	uint8 subX;
	uint8 subY;
	int32 count; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
#if defined(PACKETVER_ZERO) || PACKETVER >= 20180418
	int8 showdropeffect;
	int16 dropeffectmode;
#endif
} __attribute__((packed));
struct packet_idle_unit2 {
#if PACKETVER < 20091103
	int16 PacketType;
#if PACKETVER >= 20071106
	uint8 objecttype;
#endif
	uint32 GID;
	int16 speed;
	int16 bodyState;
	int16 healthState;
	int16 effectState;
	int16 job;
	uint16 head;
	uint16 weapon;
	uint16 accessory;
	uint16 shield;
	uint16 accessory2;
	uint16 accessory3;
	int16 headpalette;
	int16 bodypalette;
	int16 headDir;
	uint32 GUID;
	int16 GEmblemVer;
	int16 honor;
	int16 virtue;
	uint8 isPKModeON;
	uint8 sex;
	uint8 PosDir[3];
	uint8 xSize;
	uint8 ySize;
	uint8 state;
	int16 clevel;
#else // ! PACKETVER < 20091103
	UNAVAILABLE_STRUCT;
#endif // PACKETVER < 20091103
} __attribute__((packed));

struct packet_spawn_unit2 {
#if PACKETVER < 20091103
	int16 PacketType;
#if PACKETVER >= 20071106
	uint8 objecttype;
#endif
	uint32 GID;
	int16 speed;
	int16 bodyState;
	int16 healthState;
	int16 effectState;
	uint16 head;
	uint16 weapon;
	uint16 accessory;
	int16 job;
	uint16 shield;
	uint16 accessory2;
	uint16 accessory3;
	int16 headpalette;
	int16 bodypalette;
	int16 headDir;
	uint8 isPKModeON;
	uint8 sex;
	uint8 PosDir[3];
	uint8 xSize;
	uint8 ySize;
#else // ! PACKETVER < 20091103
	UNAVAILABLE_STRUCT;
#endif // PACKETVER < 20091103
} __attribute__((packed));

struct packet_spawn_unit {
	int16 PacketType;
#if PACKETVER >= 20091103
	int16 PacketLength;
	uint8 objecttype;
#endif
#if PACKETVER >= 20131223
	uint32 AID;
#endif
	uint32 GID;
	int16 speed;
	int16 bodyState;
	int16 healthState;
#if PACKETVER < 20080102
	int16 effectState;
#else
	int32 effectState;
#endif
	int16 job;
	uint16 head;
#if PACKETVER < 7
	uint16 weapon;
#else
	uint32 weapon;
#endif
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 shield;
#endif
	uint16 accessory;
#if PACKETVER < 7
	uint16 shield;
#endif
	uint16 accessory2;
	uint16 accessory3;
	int16 headpalette;
	int16 bodypalette;
	int16 headDir;
#if PACKETVER >= 20101124
	uint16 robe;
#endif
	uint32 GUID;
	int16 GEmblemVer;
	int16 honor;
#if PACKETVER > 7
	int32 virtue;
#else
	int16 virtue;
#endif
	uint8 isPKModeON;
	uint8 sex;
	uint8 PosDir[3];
	uint8 xSize;
	uint8 ySize;
	int16 clevel;
#if PACKETVER >= 20080102
	int16 font;
#endif
#if PACKETVER >= 20120221
	int32 maxHP;
	int32 HP;
	uint8 isBoss;
#endif
#if PACKETVER >= 20150513
	int16 body;
#endif
/* Might be earlier, this is when the named item bug began */
#if PACKETVER >= 20131223
	char name[NAME_LENGTH];
#endif
} __attribute__((packed));

struct packet_unit_walking {
	int16 PacketType;
#if PACKETVER >= 20091103
	int16 PacketLength;
#endif
#if PACKETVER >= 20071106
	uint8 objecttype;
#endif
#if PACKETVER >= 20131223
	uint32 AID;
#endif
	uint32 GID;
	int16 speed;
	int16 bodyState;
	int16 healthState;
#if PACKETVER < 7
	int16 effectState;
#else
	int32 effectState;
#endif
	int16 job;
	uint16 head;
#if PACKETVER < 7
	uint16 weapon;
#else
	uint32 weapon;
#endif
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 shield;
#endif
	uint16 accessory;
	uint32 moveStartTime;
#if PACKETVER < 7
	uint16 shield;
#endif
	uint16 accessory2;
	uint16 accessory3;
	int16 headpalette;
	int16 bodypalette;
	int16 headDir;
#if PACKETVER >= 20101124
	uint16 robe;
#endif
	uint32 GUID;
	int16 GEmblemVer;
	int16 honor;
#if PACKETVER > 7
	int32 virtue;
#else
	int16 virtue;
#endif
	uint8 isPKModeON;
	uint8 sex;
	uint8 MoveData[6];
	uint8 xSize;
	uint8 ySize;
	int16 clevel;
#if PACKETVER >= 20080102
	int16 font;
#endif
#if PACKETVER >= 20120221
	int32 maxHP;
	int32 HP;
	uint8 isBoss;
#endif
#if PACKETVER >= 20150513
	uint16 body;
#endif
/* Might be earlier, this is when the named item bug began */
#if PACKETVER >= 20131223
	char name[NAME_LENGTH];
#endif
} __attribute__((packed));

struct packet_idle_unit {
	int16 PacketType;
#if PACKETVER >= 20091103
	int16 PacketLength;
	uint8 objecttype;
#endif
#if PACKETVER >= 20131223
	uint32 AID;
#endif
	uint32 GID;
	int16 speed;
	int16 bodyState;
	int16 healthState;
#if PACKETVER < 20080102
	int16 effectState;
#else
	int32 effectState;
#endif
	int16 job;
	uint16 head;
#if PACKETVER < 7
	uint16 weapon;
#else
	uint32 weapon;
#endif
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 shield;
#endif
	uint16 accessory;
#if PACKETVER < 7
	uint16 shield;
#endif
	uint16 accessory2;
	uint16 accessory3;
	int16 headpalette;
	int16 bodypalette;
	int16 headDir;
#if PACKETVER >= 20101124
	uint16 robe;
#endif
	uint32 GUID;
	int16 GEmblemVer;
	int16 honor;
#if PACKETVER > 7
	int32 virtue;
#else
	int16 virtue;
#endif
	uint8 isPKModeON;
	uint8 sex;
	uint8 PosDir[3];
	uint8 xSize;
	uint8 ySize;
	uint8 state;
	int16 clevel;
#if PACKETVER >= 20080102
	int16 font;
#endif
#if PACKETVER >= 20120221
	int32 maxHP;
	int32 HP;
	uint8 isBoss;
#endif
#if PACKETVER >= 20150513
	uint16 body;
#endif
/* Might be earlier, this is when the named item bug began */
#if PACKETVER >= 20131223
	char name[NAME_LENGTH];
#endif
} __attribute__((packed));

struct packet_status_change {
	int16 PacketType;
	int16 index;
	uint32 AID;
	uint8 state;
#if PACKETVER >= 20120618
	uint32 Total;
#endif
#if PACKETVER >= 20090121
	uint32 Left;
	int32 val1;
	int32 val2;
	int32 val3;
#endif
} __attribute__((packed));

struct packet_status_change_end {
	int16 PacketType;
	int16 index;
	uint32 AID;
	uint8 state;
} __attribute__((packed));

struct packet_status_change2 {
	int16 PacketType;
	int16 index;
	uint32 AID;
	uint8 state;
	uint32 Left;
	int32 val1;
	int32 val2;
	int32 val3;
} __attribute__((packed));

struct packet_maptypeproperty2 {
	int16 PacketType;
	int16 type;
	struct {
		uint32 party             : 1;  // Show attack cursor on non-party members (PvP)
		uint32 guild             : 1;  // Show attack cursor on non-guild members (GvG)
		uint32 siege             : 1;  // Show emblem over characters' heads when in GvG (WoE castle)
		uint32 mineffect         : 1;  // Automatically enable /mineffect
		uint32 nolockon          : 1;  // TODO: What does this do? (shows attack cursor on non-party members)
		uint32 countpk           : 1;  /// Show the PvP counter
		uint32 nopartyformation  : 1;  /// Prevent party creation/modification
		uint32 bg                : 1;  // TODO: What does this do? Probably related to Battlegrounds, but I'm not sure on the effect
		uint32 nocostume         : 1;  /// Does not show costume sprite.
		uint32 usecart           : 1;  /// Allow opening cart inventory
		uint32 summonstarmiracle : 1;  // TODO: What does this do? Related to Taekwon Masters, but I have no idea.
		uint32 SpareBits         : 21; /// Currently ignored, reserved for future updates
	} flag;
} __attribute__((packed));

struct packet_bgqueue_ack {
	int16 PacketType;
	uint8 type;
	char bg_name[NAME_LENGTH];
} __attribute__((packed));

struct packet_bgqueue_notice_delete {
	int16 PacketType;
	uint8 type;
	char bg_name[NAME_LENGTH];
} __attribute__((packed));

struct packet_bgqueue_register {
	int16 PacketType;
	int16 type;
	char bg_name[NAME_LENGTH];
} __attribute__((packed));

struct packet_bgqueue_update_info {
	int16 PacketType;
	char bg_name[NAME_LENGTH];
	int32 position;
} __attribute__((packed));

struct packet_bgqueue_checkstate {
	int16 PacketType;
	char bg_name[NAME_LENGTH];
} __attribute__((packed));

struct packet_bgqueue_revoke_req {
	int16 PacketType;
	char bg_name[NAME_LENGTH];
} __attribute__((packed));

struct packet_bgqueue_battlebegin_ack {
	int16 PacketType;
	uint8 result;
	char bg_name[NAME_LENGTH];
	char game_name[NAME_LENGTH];
} __attribute__((packed));

struct packet_bgqueue_notify_entry {
	int16 PacketType;
	char name[NAME_LENGTH];
	int32 position;
} __attribute__((packed));

struct packet_bgqueue_battlebegins {
	int16 PacketType;
	char bg_name[NAME_LENGTH];
	char game_name[NAME_LENGTH];
} __attribute__((packed));

struct packet_script_clear {
	int16 PacketType;
	uint32 NpcID;
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20220518 || PACKETVER_ZERO_NUM >= 20220518
struct PACKET_ZC_BROADCASTING_SPECIAL_ITEM_OBTAIN_item {
	int16 PacketType;
	int16 PacketLength;
	uint8 type;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 ItemID;
#else
	uint16 ItemID;
#endif
	int8 len;
	char Name[NAME_LENGTH];
	int8 boxItemID_len;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 BoxItemID;
#else
	uint16 BoxItemID;
#endif
	int8 refineLevel_len;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 refineLevel;
#else
	uint16 refineLevel;
#endif
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_BROADCASTING_SPECIAL_ITEM_OBTAIN_item, 0x0bba)
#elif PACKETVER >= 20091201
/* made possible thanks to Yommy!! */
struct PACKET_ZC_BROADCASTING_SPECIAL_ITEM_OBTAIN_item {
	int16 PacketType;
	int16 PacketLength;
	uint8 type;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 ItemID;
#else
	uint16 ItemID;
#endif
	int8 len;
	char Name[NAME_LENGTH];
	int8 boxItemID_len;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 BoxItemID;
#else
	uint16 BoxItemID;
#endif
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_BROADCASTING_SPECIAL_ITEM_OBTAIN_item, 0x07fd)
#endif

/* made possible thanks to Yommy!! */
struct packet_item_drop_announce {
	int16 PacketType;
	int16 PacketLength;
	uint8 type;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 ItemID;
#else
	uint16 ItemID;
#endif
	int8 len;
	char Name[NAME_LENGTH];
	char monsterNameLen;
	char monsterName[NAME_LENGTH];
} __attribute__((packed));

struct packet_cart_additem_ack {
	int16 PacketType;
	int8 result;
} __attribute__((packed));

struct packet_banking_check {
	int16 PacketType;
	int64 Money;
	int16 Reason;
} __attribute__((packed));

struct packet_banking_deposit_req {
	int16 PacketType;
	uint32 AID;
	int32 Money;
} __attribute__((packed));

struct packet_banking_withdraw_req {
	int16 PacketType;
	uint32 AID;
	int32 Money;
} __attribute__((packed));

struct packet_banking_deposit_ack {
	int16 PacketType;
	int16 Reason;
	int64 Money;
	int32 Balance;
} __attribute__((packed));

struct packet_banking_withdraw_ack {
	int16 PacketType;
	int16 Reason;
	int64 Money;
	int32 Balance;
} __attribute__((packed));

/* Roulette System [Yommy/Hercules] */
struct packet_roulette_open_ack {
	int16 PacketType;
	int8 Result;
	int32 Serial;
	int8 Step;
	int8 Idx;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 AdditionItemID;
#else
	uint16 AdditionItemID;
#endif
	int32 GoldPoint;
	int32 SilverPoint;
	int32 BronzePoint;
} __attribute__((packed));

struct packet_roulette_info_ack {
	int16 PacketType;
	int16 PacketLength;
	uint32 RouletteSerial;
	struct {
		uint16 Row;
		uint16 Position;
#if PACKETVER >= 20180511
		uint32 ItemId;
		uint16 Count;
		uint16 unused;
#else
		uint16 ItemId;
		uint16 Count;
#endif
	} ItemInfo[42];
} __attribute__((packed));

struct packet_roulette_close_ack {
	int16 PacketType;
	uint8 Result;
} __attribute__((packed));

struct packet_roulette_generate_ack {
	int16 PacketType;
	uint8 Result;
	uint16 Step;
	uint16 Idx;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 AdditionItemID;
#else
	uint16 AdditionItemID;
#endif
	int32 RemainGold;
	int32 RemainSilver;
	int32 RemainBronze;
} __attribute__((packed));

struct packet_roulette_itemrecv_req {
	int16 PacketType;
	uint8 Condition;
} __attribute__((packed));

struct packet_roulette_itemrecv_ack {
	int16 PacketType;
	uint8 Result;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 AdditionItemID;
#else
	uint16 AdditionItemID;
#endif
} __attribute__((packed));

struct packet_itemlist_normal {
	int16 PacketType;
	int16 PacketLength;
#if PACKETVER_RE_NUM >= 20180912 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
	uint8 invType;
#endif
	struct NORMALITEM_INFO list[MAX_ITEMLIST];
} __attribute__((packed));

struct packet_itemlist_equip {
	int16 PacketType;
	int16 PacketLength;
#if PACKETVER_RE_NUM >= 20180912 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
	uint8 invType;
#endif
	struct EQUIPITEM_INFO list[MAX_ITEMLIST];
} __attribute__((packed));

struct ZC_STORE_ITEMLIST_NORMAL {
	int16 PacketType;
	int16 PacketLength;
#if PACKETVER_RE_NUM >= 20180912 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
	uint8 invType;
#endif
#if PACKETVER >= 20120925 && PACKETVER_RE_NUM < 20180829 && PACKETVER_ZERO_NUM < 20180919 && PACKETVER_MAIN_NUM < 20181002
	char name[NAME_LENGTH];
#endif
	struct NORMALITEM_INFO list[MAX_ITEMLIST];
} __attribute__((packed));

#if PACKETVER_RE_NUM >= 20180829 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
struct PACKET_ZC_INVENTORY_START {
	int16 packetType;
#if PACKETVER_RE_NUM >= 20180919 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
	int16 packetLength;
#endif
#if PACKETVER_RE_NUM >= 20180912 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
	uint8 invType;
#endif
#if PACKETVER_RE_NUM >= 20180919 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
	char name[];
#else
	char name[NAME_LENGTH];
#endif
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_INVENTORY_START, 0x0b08);
#endif  // PACKETVER_RE_NUM >= 20180829 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002

#if PACKETVER_RE_NUM >= 20180829 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
struct PACKET_ZC_INVENTORY_END {
	int16 packetType;
#if PACKETVER_RE_NUM >= 20180912 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
	uint8 invType;
#endif
	char flag;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_INVENTORY_END, 0x0b0b);
#endif  // PACKETVER_RE_NUM >= 20180829 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002

struct ZC_STORE_ITEMLIST_EQUIP {
	int16 PacketType;
	int16 PacketLength;
#if PACKETVER_RE_NUM >= 20180912 || PACKETVER_ZERO_NUM >= 20180919 || PACKETVER_MAIN_NUM >= 20181002
	uint8 invType;
#endif
#if PACKETVER >= 20120925 && PACKETVER_RE_NUM < 20180829 && PACKETVER_ZERO_NUM < 20180919 && PACKETVER_MAIN_NUM < 20181002
	char name[NAME_LENGTH];
#endif
	struct EQUIPITEM_INFO list[MAX_ITEMLIST];
} __attribute__((packed));

struct packet_equip_item {
	int16 PacketType;
	uint16 index;
#if PACKETVER >= 20120925
	uint32 wearLocation;
#else
	uint16 wearLocation;
#endif
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20121205 || PACKETVER_RE_NUM >= 20121107 || defined(PACKETVER_ZERO)
struct PACKET_ZC_REQ_WEAR_EQUIP_ACK {
	int16 PacketType;
	uint16 index;
	uint32 wearLocation;
	uint16 wItemSpriteNumber;
	uint8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_REQ_WEAR_EQUIP_ACK, 0x0999)
#elif PACKETVER_MAIN_NUM >= 20101123 || PACKETVER_RE_NUM >= 20100629
struct PACKET_ZC_REQ_WEAR_EQUIP_ACK {
	int16 PacketType;
	uint16 index;
	uint16 wearLocation;
	uint16 wItemSpriteNumber;
	uint8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_REQ_WEAR_EQUIP_ACK, 0x00aa)
#else  // PACKETVER_MAIN_NUM >= 20121205 || PACKETVER_RE_NUM >= 20121107 || defined(PACKETVER_ZERO)
struct PACKET_ZC_REQ_WEAR_EQUIP_ACK {
	int16 PacketType;
	uint16 index;
	uint16 wearLocation;
	uint8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_REQ_WEAR_EQUIP_ACK, 0x00aa)
#endif  // PACKETVER_MAIN_NUM >= 20121205 || PACKETVER_RE_NUM >= 20121107 || defined(PACKETVER_ZERO)

struct packet_unequipitem_ack {
	int16 PacketType;
	uint16 index;
#if PACKETVER >= 20120925
	uint32 wearLocation;
#else
	uint16 wearLocation;
#endif
	uint8 result;
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_EQUIPWIN_MICROSCOPE {
	int16 PacketType;
	int16 PacketLength;
	char characterName[NAME_LENGTH];
	int16 job;
	int16 head;
	int16 accessory;
	int16 accessory2;
	int16 accessory3;
	int16 robe;
	int16 headpalette;
	int16 bodypalette;
	int16 body2;
	uint8 sex;
	struct EQUIPITEM_INFO list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_EQUIPWIN_MICROSCOPE, 0x0b37);
#elif PACKETVER_MAIN_NUM >= 20180801 || PACKETVER_RE_NUM >= 20180801 || PACKETVER_ZERO_NUM >= 20180808
struct PACKET_ZC_EQUIPWIN_MICROSCOPE {
	int16 PacketType;
	int16 PacketLength;
	char characterName[NAME_LENGTH];
	int16 job;
	int16 head;
	int16 accessory;
	int16 accessory2;
	int16 accessory3;
	int16 robe;
	int16 headpalette;
	int16 bodypalette;
	int16 body2;
	uint8 sex;
	struct EQUIPITEM_INFO list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_EQUIPWIN_MICROSCOPE, 0x0b03);
#elif PACKETVER >= 20140820
struct PACKET_ZC_EQUIPWIN_MICROSCOPE {
	int16 PacketType;
	int16 PacketLength;
	char characterName[NAME_LENGTH];
	int16 job;
	int16 head;
	int16 accessory;
	int16 accessory2;
	int16 accessory3;
	int16 robe;
	int16 headpalette;
	int16 bodypalette;
	uint8 sex;
	struct EQUIPITEM_INFO list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_EQUIPWIN_MICROSCOPE, 0x0a2d);
#elif PACKETVER_MAIN_NUM >= 20121205 || PACKETVER_RE_NUM >= 20121107
struct PACKET_ZC_EQUIPWIN_MICROSCOPE {
	int16 PacketType;
	int16 PacketLength;
	char characterName[NAME_LENGTH];
	int16 job;
	int16 head;
	int16 accessory;
	int16 accessory2;
	int16 accessory3;
	int16 robe;
	int16 headpalette;
	int16 bodypalette;
	uint8 sex;
	struct EQUIPITEM_INFO list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_EQUIPWIN_MICROSCOPE, 0x0997);
#elif PACKETVER_MAIN_NUM >= 20111207 || PACKETVER_RE_NUM >= 20111122
struct PACKET_ZC_EQUIPWIN_MICROSCOPE {
	int16 PacketType;
	int16 PacketLength;
	char characterName[NAME_LENGTH];
	int16 job;
	int16 head;
	int16 accessory;
	int16 accessory2;
	int16 accessory3;
	int16 robe;
	int16 headpalette;
	int16 bodypalette;
	uint8 sex;
	struct EQUIPITEM_INFO list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_EQUIPWIN_MICROSCOPE, 0x0906);
#elif PACKETVER >= 20101123
struct PACKET_ZC_EQUIPWIN_MICROSCOPE {
	int16 PacketType;
	int16 PacketLength;
	char characterName[NAME_LENGTH];
	int16 job;
	int16 head;
	int16 accessory;
	int16 accessory2;
	int16 accessory3;
	int16 robe;
	int16 headpalette;
	int16 bodypalette;
	uint8 sex;
	struct EQUIPITEM_INFO list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_EQUIPWIN_MICROSCOPE, 0x0859);
#elif PACKETVER_AD_NUM >= 20071211 || PACKETVER_SAK_NUM >= 20071127 || PACKETVER_MAIN_NUM >= 20071211 || defined(PACKETVER_RE)
struct PACKET_ZC_EQUIPWIN_MICROSCOPE {
	int16 PacketType;
	int16 PacketLength;
	char characterName[NAME_LENGTH];
	int16 job;
	int16 head;
	int16 accessory;
	int16 accessory2;
	int16 accessory3;
	int16 headpalette;
	int16 bodypalette;
	uint8 sex;
	struct EQUIPITEM_INFO list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_EQUIPWIN_MICROSCOPE, 0x02d7);
#endif

struct packet_notify_bounditem {
	int16 PacketType;
	uint16 index;
} __attribute__((packed));

struct packet_skill_entry {
	int16 PacketType;
#if PACKETVER >= 20110718
	int16 PacketLength;
#endif
	uint32 AID;
	uint32 creatorAID;
	int16 xPos;
	int16 yPos;
#if PACKETVER >= 20121212
	int32 job;
#else
	uint8 job;
#endif
#if PACKETVER >= 20110718
	int8 RadiusRange;
#endif
	uint8 isVisible;
#if PACKETVER >= 20130731
	uint8 level;
#endif
} __attribute__((packed));

struct packet_graffiti_entry {
	int16 PacketType;
	uint32 AID;
	uint32 creatorAID;
	int16 xPos;
	int16 yPos;
	uint8 job;
	uint8 isVisible;
	uint8 isContens;
	char msg[80];
} __attribute__((packed));

struct packet_damage {
	int16 PacketType;
	uint32 GID;
	uint32 targetGID;
	uint32 startTime;
	int32 attackMT;
	int32 attackedMT;
#if PACKETVER < 20071113
	int16 damage;
#else
	int32 damage;
#endif
#if PACKETVER >= 20131223
	uint8 is_sp_damaged;
#endif
	int16 count;
	uint8 action;
#if PACKETVER < 20071113
	int16 leftDamage;
#else
	int32 leftDamage;
#endif
} __attribute__((packed));

struct packet_gm_monster_item {
	int16 PacketType;
#if PACKETVER >= 20131218
	char str[100];
#else
	char str[24];
#endif
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20130911 || PACKETVER_RE_NUM >= 20130911 || defined(PACKETVER_ZERO)
struct PACKET_CZ_NPC_MARKET_PURCHASE_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 ITID;
#else
	uint16 ITID;
#endif
	int32 qty;
} __attribute__((packed));

struct PACKET_CZ_NPC_MARKET_PURCHASE {
	int16 PacketType;
	int16 PacketLength;
	struct PACKET_CZ_NPC_MARKET_PURCHASE_sub list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_NPC_MARKET_PURCHASE, 0x09d6)
#endif

#if PACKETVER_MAIN_NUM >= 20210203 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_NPC_MARKET_OPEN_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 nameid;
#else
	uint16 nameid;
#endif
	uint8 type;
	uint32 price;
	uint32 qty;
	uint16 weight;
	uint32 location;
} __attribute__((packed));
struct PACKET_ZC_NPC_MARKET_OPEN {
	int16 packetType;
	int16 packetLength;
	struct PACKET_ZC_NPC_MARKET_OPEN_sub list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NPC_MARKET_OPEN, 0x0b7a);
#elif PACKETVER_MAIN_NUM >= 20131120 || PACKETVER_RE_NUM >= 20131106 || defined(PACKETVER_ZERO)
/* inner struct figured by Ind after some annoying hour of debugging (data Thanks to Yommy) */
struct PACKET_ZC_NPC_MARKET_OPEN_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 nameid;
#else
	uint16 nameid;
#endif
	uint8 type;
	uint32 price;
	uint32 qty;
	uint16 weight;
} __attribute__((packed));
struct PACKET_ZC_NPC_MARKET_OPEN {
	int16 packetType;
	int16 packetLength;
	struct PACKET_ZC_NPC_MARKET_OPEN_sub list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NPC_MARKET_OPEN, 0x09d5);
#endif

struct packet_wis_end {
	int16 PacketType;
	int8 result;
#if PACKETVER >= 20131223
	uint32 AID;
#endif
} __attribute__((packed));


struct packet_party_leader_changed {
	int16 PacketType;
	uint32 prev_leader_aid;
	uint32 new_leader_aid;
} __attribute__((packed));

#ifdef HOTKEY_SAVING
struct hotkey_data {
	int8 isSkill; // 0: Item, 1:Skill
	uint32 id;    // Item/Skill ID
	int16 count;  // Item Quantity/Skill Level
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20190522 || PACKETVER_RE_NUM >= 20190508 || PACKETVER_ZERO_NUM >= 20190605
#define MAX_HOTKEYS_PACKET 38
struct PACKET_ZC_SHORTCUT_KEY_LIST {
	int16 packetType;
	int8 rotate;
	int16 tab;
	struct hotkey_data hotkey[MAX_HOTKEYS_PACKET];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SHORTCUT_KEY_LIST, 0x0b20);
#elif PACKETVER_MAIN_NUM >= 20141022 || PACKETVER_RE_NUM >= 20141015 || defined(PACKETVER_ZERO)
#define MAX_HOTKEYS_PACKET 38
struct PACKET_ZC_SHORTCUT_KEY_LIST {
	int16 packetType;
	int8 rotate;
	struct hotkey_data hotkey[MAX_HOTKEYS_PACKET];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SHORTCUT_KEY_LIST, 0x0a00);
#elif PACKETVER_MAIN_NUM >= 20090617 || PACKETVER_RE_NUM >= 20090617 || PACKETVER_SAK_NUM >= 20090617
#define MAX_HOTKEYS_PACKET 38
struct PACKET_ZC_SHORTCUT_KEY_LIST {
	int16 packetType;
	struct hotkey_data hotkey[MAX_HOTKEYS_PACKET];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SHORTCUT_KEY_LIST, 0x07d9);
#elif PACKETVER_MAIN_NUM >= 20090603 || PACKETVER_RE_NUM >= 20090603 || PACKETVER_SAK_NUM >= 20090603
#define MAX_HOTKEYS_PACKET 36
struct PACKET_ZC_SHORTCUT_KEY_LIST {
	int16 packetType;
	struct hotkey_data hotkey[MAX_HOTKEYS_PACKET];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SHORTCUT_KEY_LIST, 0x07d9);
#elif PACKETVER_MAIN_NUM >= 20070711 || PACKETVER_RE_NUM >= 20080827 || PACKETVER_AD_NUM >= 20070711 || PACKETVER_SAK_NUM >= 20070628
#define MAX_HOTKEYS_PACKET 27
struct PACKET_ZC_SHORTCUT_KEY_LIST {
	int16 packetType;
	struct hotkey_data hotkey[MAX_HOTKEYS_PACKET];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SHORTCUT_KEY_LIST, 0x02b9);
#endif

#if PACKETVER_MAIN_NUM >= 20070618 || defined(PACKETVER_RE) || defined(PACKETVER_ZERO) || PACKETVER_AD_NUM >= 20070618 || PACKETVER_SAK_NUM >= 20070618
struct PACKET_CZ_SHORTCUT_KEY_CHANGE1 {
	int16 packetType;
	uint16 index;
	struct hotkey_data hotkey;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_SHORTCUT_KEY_CHANGE1, 0x02ba);
#endif

#if PACKETVER_MAIN_NUM >= 20190522 || PACKETVER_RE_NUM >= 20190508 || PACKETVER_ZERO_NUM >= 20190605
struct PACKET_CZ_SHORTCUT_KEY_CHANGE2 {
	int16 packetType;
	uint16 tab;
	uint16 index;
	struct hotkey_data hotkey;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_SHORTCUT_KEY_CHANGE2, 0x0b21);
#endif

#if PACKETVER_MAIN_NUM >= 20140129 || PACKETVER_RE_NUM >= 20140129 || defined(PACKETVER_ZERO)
struct PACKET_CZ_SHORTCUTKEYBAR_ROTATE1 {
	int16 packetType;
	uint8 rowshift;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_SHORTCUTKEYBAR_ROTATE1, 0x0a01);
#endif

#if PACKETVER_MAIN_NUM >= 20190522 || PACKETVER_RE_NUM >= 20190508 || PACKETVER_ZERO_NUM >= 20190605
struct PACKET_CZ_SHORTCUTKEYBAR_ROTATE2 {
	int16 packetType;
	uint16 tab;
	uint8 rowshift;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_SHORTCUTKEYBAR_ROTATE2, 0x0b22);
#endif

#endif // HOTKEY_SAVING

/**
 * MISSION_HUNT_INFO (PACKETVER >= 20141022)
 * MISSION_HUNT_INFO_EX (PACKETVER >= 20150513)
 */
struct packet_mission_info_sub {
#if PACKETVER_ZERO_NUM >= 20181010 || PACKETVER >= 20181017
	uint32 huntIdent;
	uint32 huntIdent2;
	uint32 mobType;
#elif PACKETVER >= 20150513
	uint32 huntIdent;
	uint32 mobType;
#endif
	uint32 mob_id;
#if PACKETVER >= 20150513
	int16 levelMin;
	int16 levelMax;
#endif
	int16 huntCount;
	int16 maxCount;
	char mobName[NAME_LENGTH];
} __attribute__((packed));

/**
 * PACKET_ZC_ALL_QUEST_LIST2_INFO (PACKETVER >= 20141022)
 * PACKET_ZC_ALL_QUEST_LIST3_INFO (PACKETVER >= 20150513)
 */
struct packet_quest_list_info {
	int32 questID;
	int8 active;
#if PACKETVER >= 20141022
	int32 quest_svrTime;
	int32 quest_endTime;
	int16 hunting_count;
	struct packet_mission_info_sub objectives[]; // Note: This will be < MAX_QUEST_OBJECTIVES
#endif // PACKETVER >= 20141022
} __attribute__((packed));

/**
 * Header for:
 * PACKET_ZC_ALL_QUEST_LIST (PACKETVER < 20141022)
 * PACKET_ZC_ALL_QUEST_LIST2 (PACKETVER >= 20141022)
 * PACKET_ZC_ALL_QUEST_LIST3 (PACKETVER >= 20150513)
 *
 * @remark
 *     Contains (is followed by) a variable-length array of packet_quest_list_info
 */
struct packet_quest_list_header {
	uint16 PacketType;
	uint16 PacketLength;
	int32 questCount;
	//struct packet_quest_list_info list[]; // Variable-length
} __attribute__((packed));

struct packet_chat_message {
	uint16 packet_id;
	int16 packet_len;
	char message[];
} __attribute__((packed));

struct packet_whisper_message {
	uint16 packet_id;
	int16 packet_len;
	char name[NAME_LENGTH];
	char message[];
} __attribute__((packed));

/* RoDEX */
struct PACKET_CZ_ADD_ITEM_TO_MAIL {
	int16 PacketType;
	int16 index;
	int32 count; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
} __attribute__((packed));

// [4144] this packet exists from
// PACKETVER_MAIN_NUM >= 20141112 || PACKETVER_RE_NUM >= 20140924 || defined(PACKETVER_ZERO)
// but used only packet versions with known struct
#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_ACK_ADD_ITEM_RODEX {
	int16 PacketType;
	int8 result;
	int16 index;
	int32 count; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	int8 type;
	int8 IsIdentified;
	int8 IsDamaged;
	struct EQUIPSLOTINFO slot;
	struct ItemOptions optionData[MAX_ITEM_OPTIONS];
	int16 weight;
	uint8 favorite;
	uint32 location;
	int8 refiningLevel;
	int8 grade;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_ADD_ITEM_RODEX, 0x0b3f);
#elif PACKETVER >= 20141119
struct PACKET_ZC_ACK_ADD_ITEM_RODEX {
	int16 PacketType;
	int8 result;
	int16 index;
	int16 count;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	int8 type;
	int8 IsIdentified;
	int8 IsDamaged;
	int8 refiningLevel;
	struct EQUIPSLOTINFO slot;
	struct ItemOptions optionData[MAX_ITEM_OPTIONS];
	int16 weight;
	uint8 favorite;
	uint32 location;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_ADD_ITEM_RODEX, 0x0a05);
#endif  // PACKETVER >= 20141119


struct PACKET_CZ_REQ_OPEN_WRITE_MAIL {
	int16 PacketType;
	char receiveName[NAME_LENGTH];
} __attribute__((packed));

struct PACKET_ZC_ACK_OPEN_WRITE_MAIL {
	int16 PacketType;
	char receiveName[NAME_LENGTH];
	int8 result;
} __attribute__((packed));

struct PACKET_CZ_REQ_REMOVE_ITEM_MAIL {
	int16 PacketType;
	int16 index;
	int32 cnt; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
} __attribute__((packed));

struct PACKET_ZC_ACK_REMOVE_ITEM_MAIL {
	int16 PacketType;
	int8 result;
	int16 index;
	int32 cnt; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
	int16 weight;
} __attribute__((packed));

struct PACKET_CZ_SEND_MAIL {
	int16 PacketType;
	int16 PacketLength;
	char receiveName[24];
	char senderName[24];
	int64 zeny;
	int16 Titlelength;
	int16 TextcontentsLength;
#if PACKETVER > 20160600
	int32 receiver_char_id;
#endif // PACKETVER > 20160600
	char string[];
} __attribute__((packed));

struct PACKET_ZC_WRITE_MAIL_RESULT {
	int16 PacketType;
	int8 result;
} __attribute__((packed));

#if PACKETVER >= 20140423
struct PACKET_CZ_CHECKNAME1 {
	int16 PacketType;
	char Name[24];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_CHECKNAME1, 0x0a13)
#endif  // PACKETVER >= 20140423

#if PACKETVER_MAIN_NUM >= 20201104 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20201118
struct PACKET_CZ_CHECKNAME2 {
	int16 PacketType;
	char Name[24];
	char own_char;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_CHECKNAME2, 0x0b97)
#endif  // PACKETVER_MAIN_NUM >= 20201104 || PACKETVER_ZERO_NUM >= 20201118

#if PACKETVER >= 20160302
struct PACKET_ZC_CHECKNAME {
	int16 PacketType;
	int32 CharId;
	int16 Class;
	int16 BaseLevel;
	char Name[24];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_CHECKNAME, 0x0a51)
#elif PACKETVER >= 20141119
struct PACKET_ZC_CHECKNAME {
	int16 PacketType;
	int32 CharId;
	int16 Class;
	int16 BaseLevel;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_CHECKNAME, 0x0a14)
#endif

struct PACKET_ZC_NOTIFY_UNREADMAIL {
	int16 PacketType;
	char result;
} __attribute__((packed));

struct maillistinfo {
#if PACKETVER >= 20170419
	uint8 openType;
#endif
	int64 MailID;
	int8 Isread;
	uint8 type;
	char SenderName[24];
#if PACKETVER < 20170419
	int32 regDateTime;
#endif
	int32 expireDateTime;
	int16 Titlelength;
	char title[];
} __attribute__((packed));

struct PACKET_ZC_MAIL_LIST {
	int16 PacketType;
	int16 PacketLength;
#if PACKETVER < 20170419
	int8 opentype;
	int8 cnt;
#endif
	int8 IsEnd;
} __attribute__((packed));

struct PACKET_CZ_REQ_NEXT_MAIL_LIST {
	int16 PacketType;
	int8 opentype;
	int64 Lower_MailID;
} __attribute__((packed));

struct PACKET_CZ_REQ_OPEN_MAIL {
	int16 PacketType;
#if PACKETVER >= 20170419
	int64 char_Upper_MailID;
	int64 return_Upper_MailID;
	int64 account_Upper_MailID;
#else
	int8 opentype;
	int64 Upper_MailID;
#endif
} __attribute__((packed));

struct PACKET_CZ_REQ_READ_MAIL {
	int16 PacketType;
	int8 opentype;
	int64 MailID;
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_ACK_READ_RODEX_SUB {
	int32 count; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 ITID;
#else
	uint16 ITID;
#endif
	int8 IsIdentified;
	int8 IsDamaged;
	struct EQUIPSLOTINFO slot;
	uint32 location;
	uint8 type;
	uint16 viewSprite;
	uint16 bindOnEquip;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
	int8 refiningLevel;
	int8 grade;
} __attribute__((packed));

struct PACKET_ZC_ACK_READ_RODEX {
	int16 PacketType;
	int16 PacketLength;
	int8 opentype;
	int64 MailID;
	int16 TextcontentsLength;
	int64 zeny;
	int8 ItemCnt;
	char Textcontent[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_READ_RODEX, 0x0b63);
// [4144] date unconfirmed
#elif PACKETVER >= 20140115
struct PACKET_ZC_ACK_READ_RODEX_SUB {
	int16 count;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 ITID;
#else
	uint16 ITID;
#endif
	int8 IsIdentified;
	int8 IsDamaged;
	int8 refiningLevel;
	struct EQUIPSLOTINFO slot;
	uint32 location;
	uint8 type;
	uint16 viewSprite;
	uint16 bindOnEquip;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
} __attribute__((packed));

struct PACKET_ZC_ACK_READ_RODEX {
	int16 PacketType;
	int16 PacketLength;
	int8 opentype;
	int64 MailID;
	int16 TextcontentsLength;
	int64 zeny;
	int8 ItemCnt;
	char Textcontent[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_READ_RODEX, 0x09eb);
#endif  // PACKETVER >= 20140115

struct PACKET_CZ_REQ_DELETE_MAIL {
	int16 PacketType;
	int8 opentype;
	int64 MailID;
} __attribute__((packed));

struct PACKET_ZC_ACK_DELETE_MAIL {
	int16 PacketType;
	int8 opentype;
	int64 MailID;
} __attribute__((packed));

struct PACKET_CZ_REQ_REFRESH_MAIL_LIST {
	int16 PacketType;
#if PACKETVER >= 20170419
	int64 Upper_MailID;
	int8 unknown[16];
#else
	int8 opentype;
	int64 Upper_MailID;
#endif
} __attribute__((packed));

struct PACKET_CZ_REQ_ZENY_FROM_MAIL {
	int16 PacketType;
	int64 MailID;
	int8 opentype;
} __attribute__((packed));

struct PACKET_ZC_ACK_ZENY_FROM_MAIL {
	int16 PacketType;
	int64 MailID;
	int8 opentype;
	int8 result;
} __attribute__((packed));

struct PACKET_CZ_REQ_ITEM_FROM_MAIL {
	int16 PacketType;
	int64 MailID;
	int8 opentype;
} __attribute__((packed));

struct PACKET_ZC_ACK_ITEM_FROM_MAIL {
	int16 PacketType;
	int64 MailID;
	int8 opentype;
	int8 result;
} __attribute__((packed));

struct PACKET_ZC_SKILL_SCALE {
	int16 PacketType;
	uint32 AID;
	int16 skill_id;
	int16 skill_lv;
	int16 x;
	int16 y;
	uint32 casttime;
} __attribute__((packed));

struct ZC_PROGRESS_ACTOR {
	int16 PacketType;
	int32 GID;
	int32 color;
	uint32 time;
} __attribute__((packed));

struct PACKET_ZC_ADD_MEMBER_TO_GROUP {
	int16 packetType;
	uint32 AID;
#if PACKETVER >= 20171207
	uint32 GID;
#endif
	uint32 leader;
#if PACKETVER_MAIN_NUM >= 20170524 || PACKETVER_RE_NUM >= 20170502 || defined(PACKETVER_ZERO)
	int16 class_;
	int16 baseLevel;
#endif
	int16 x;
	int16 y;
	uint8 offline;
	char partyName[NAME_LENGTH];
	char playerName[NAME_LENGTH];
	char mapName[MAP_NAME_LENGTH_EXT];
	int8 sharePickup;
	int8 shareLoot;
} __attribute__((packed));

struct PACKET_ZC_GROUP_LIST_SUB {
	uint32 AID;
#if PACKETVER >= 20171207
	uint32 GID;
#endif
	char playerName[NAME_LENGTH];
	char mapName[MAP_NAME_LENGTH_EXT];
	uint8 leader;
	uint8 offline;
#if PACKETVER_MAIN_NUM >= 20170524 || PACKETVER_RE_NUM >= 20170502 || defined(PACKETVER_ZERO)
	int16 class_;
	int16 baseLevel;
#endif
} __attribute__((packed));

struct PACKET_ZC_GROUP_LIST {
	int16 packetType;
	int16 packetLen;
	char partyName[NAME_LENGTH];
	struct PACKET_ZC_GROUP_LIST_SUB members[];
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20130626 || PACKETVER_RE_NUM >= 20130605 || defined(PACKETVER_ZERO)
struct PACKET_ZC_CLANINFO {
	int16 PacketType;
	int16 PacketLength;
	uint32 ClanID;
	char ClanName[NAME_LENGTH];
	char MasterName[NAME_LENGTH];
	char Map[MAP_NAME_LENGTH_EXT];
	uint8 AllyCount;
	uint8 AntagonistCount;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_CLANINFO, 0x098a);
#endif

struct PACKET_ZC_NOTIFY_CLAN_CONNECTINFO {
	int16 PacketType;
	int16 NumConnect;
	int16 NumTotal;
} __attribute__((packed));

struct PACKET_ZC_ACK_CLAN_LEAVE {
	int16 PacketType;
} __attribute__((packed));

struct PACKET_ZC_NOTIFY_CLAN_CHAT {
	int16 PacketType;
	int16 PacketLength;
	char MemberName[NAME_LENGTH];
	char Message[];
} __attribute__((packed));

/**
 * PACKET_ZC_MISSION_HUNT (PACKETVER < 20150513)
 * PACKET_ZC_MISSION_HUNT_EX (PACKETVER >= 20150513)
 */
struct packet_quest_hunt_sub {
#if PACKETVER_ZERO_NUM >= 20181010 || PACKETVER >= 20181017
	uint32 huntIdent;
	uint32 huntIdent2;
	uint32 mobType;
#elif PACKETVER >= 20150513
	uint32 huntIdent;
	uint32 mobType;
#endif
	uint32 mob_id;
#if PACKETVER >= 20150513
	int16 levelMin;
	int16 levelMax;
#endif
	int16 huntCount;
	char mobName[NAME_LENGTH];
} __attribute__((packed));

/**
 * Header for:
 * PACKET_ZC_ADD_QUEST (PACKETVER < 20150513)
 * PACKET_ZC_ADD_QUEST_EX (PACKETVER >= 20150513)
 */
struct packet_quest_add_header {
	uint16 PacketType;
	uint32 questID;
	uint8 active;
	int32 quest_svrTime;
	int32 quest_endTime;
	int16 count;
	struct packet_quest_hunt_sub objectives[];
} __attribute__((packed));

/**
 * PACKET_MOB_HUNTING (PACKETVER < 20150513)
 * PACKET_MOB_HUNTING_EX (PACKETVER >= 20150513)
 */
struct packet_quest_update_hunt {
	uint32 questID;
#if PACKETVER_ZERO_NUM >= 20181010 || PACKETVER >= 20181017
	uint32 huntIdent;
	uint32 huntIdent2;
#elif PACKETVER >= 20150513
	uint32 huntIdent;
#else
	uint32 mob_id;
#endif // PACKETVER < 20150513
	int16 maxCount;
	int16 count;
} __attribute__((packed));

/**
 * Header for:
 * PACKET_ZC_UPDATE_MISSION_HUNT (PACKETVER < 20150513)
 * PACKET_ZC_UPDATE_MISSION_HUNT_EX (PACKETVER >= 20150513)
 */
struct packet_quest_update_header {
	uint16 PacketType;
	uint16 PacketLength;
	int16 count;
	struct packet_quest_update_hunt objectives[];
} __attribute__((packed));

/**
 * Header for:
 * PACKET_MOB_HUNTING (PACKETVER >= 20150513)
 */
struct packet_quest_hunt_info_sub {
	uint32 questID;
	uint32 mob_id;
	int16 maxCount;
	int16 count;
} __attribute__((packed));

/**
 * Header for:
 * ZC_HUNTING_QUEST_INFO (PACKETVER >= 20150513)
 */
struct packet_quest_hunt_info {
	uint16 PacketType;
	uint16 PacketLength;
	struct packet_quest_hunt_info_sub info[];
} __attribute__((packed));

struct PACKET_ZC_FORMATSTRING_MSG {
	uint16 PacketType;
	uint16 PacketLength;
	uint16 MessageId;
	char MessageString[];
} __attribute__((packed));

struct PACKET_ZC_FORMATSTRING_MSG_COLOR {
	uint16 PacketType;
	uint16 PacketLength;
	uint16 messageId;
#if PACKETVER >= 20160406
	uint32 color;
#endif
	char messageString[];
} __attribute__((packed));

struct PACKET_ZC_MSG_COLOR {
	uint16 PacketType;
	uint16 MessageId;
	uint32 MessageColor;
} __attribute__((packed));

struct PACKET_CZ_OPEN_UI {
	int16 PacketType;
	int8 UIType;
} __attribute__((packed));

#if PACKETVER >= 20171122
struct PACKET_ZC_UI_OPEN {
	int16 PacketType;
	int8 UIType;
	int32 data;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_UI_OPEN, 0x0ae2);
#elif PACKETVER >= 20151202
struct PACKET_ZC_UI_OPEN {
	int16 PacketType;
	int8 UIType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_UI_OPEN, 0x0a38);
#endif

#if PACKETVER_MAIN_NUM >= 20210203 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_UI_OPEN2 {
	int16 PacketType;
	int8 UIType;
	int64 data;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_UI_OPEN2, 0x0b9a);
#endif  // PACKETVER_MAIN_NUM >= 20210203 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

struct PACKET_ZC_UI_ACTION {
	int16 PacketType;
	int32 UIType;
	int32 data;
} __attribute__((packed));

struct PACKET_CZ_PRIVATE_AIRSHIP_REQUEST {
	int16 PacketType;
	char mapName[MAP_NAME_LENGTH_EXT];
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 ItemID;
#else
	uint16 ItemID;
#endif
} __attribute__((packed));

struct PACKET_ZC_PRIVATE_AIRSHIP_RESPONSE {
	int16 PacketType;
	uint32 flag;
} __attribute__((packed));

struct PACKET_CZ_REQ_STYLE_CHANGE {
	int16 PacketType;
	int16 HeadPalette;
	int16 HeadStyle;
	int16 BodyPalette;
	int16 TopAccessory;
	int16 MidAccessory;
	int16 BottomAccessory;
} __attribute__((packed));

struct PACKET_CZ_REQ_STYLE_CHANGE2 {
	int16 PacketType;
	int16 HeadPalette;
	int16 HeadStyle;
	int16 BodyPalette;
	int16 TopAccessory;
	int16 MidAccessory;
	int16 BottomAccessory;
	int16 BodyStyle;
} __attribute__((packed));

struct PACKET_ZC_STYLE_CHANGE_RES {
	int16 PacketType;
	int8 flag;
} __attribute__((packed));

struct pet_evolution_items {
	int16 index;
	int16 amount;
} __attribute__((packed));

struct PACKET_CZ_PET_EVOLUTION {
	int16 PacketType;
	uint16 PacketLength;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 EvolvedPetEggID;
#else
	uint16 EvolvedPetEggID;
#endif
	// struct pet_evolution_items items[];
} __attribute__((packed));

struct packet_ZC_REFUSE_LOGIN {
	int16 PacketType;
#if PACKETVER >= 20101123
	uint32 error_code;
#else
	uint8 error_code;
#endif
	char block_date[20];
} __attribute__((packed));

struct PACKET_ZC_NOTIFY_CHAT {
	int16 PacketType;
	int16 PacketLength;
	uint32 GID;
	char Message[];
} __attribute__((packed));

struct PACKET_ZC_NOTIFY_PLAYERCHAT {
	int16 PacketType;
	int16 PacketLength;
	char Message[];
} __attribute__((packed));

struct PACKET_ZC_ITEM_ENTRY {
	int16 packetType;
	uint32 AID;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 identify;
	uint16 x;
	uint16 y;
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
	uint8 subX;
	uint8 subY;
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_ADD_ITEM_TO_STORE {
	int16 packetType;
	int16 index;
	int32 amount;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 itemType;
	uint8 identified;
	uint8 damaged;
	struct EQUIPSLOTINFO slot;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
	uint8 refine;
	uint8 grade;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ADD_ITEM_TO_STORE, 0x0b44)
#elif PACKETVER_MAIN_NUM >= 20140813 || PACKETVER_RE_NUM >= 20140402 || defined(PACKETVER_ZERO)
struct PACKET_ZC_ADD_ITEM_TO_STORE {
	int16 packetType;
	int16 index;
	int32 amount;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 itemType;
	uint8 identified;
	uint8 damaged;
	uint8 refine;
	struct EQUIPSLOTINFO slot;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ADD_ITEM_TO_STORE, 0x0a0a)
// [4144] this version unconfirmed
#elif PACKETVER >= 5
struct PACKET_ZC_ADD_ITEM_TO_STORE {
	int16 packetType;
	int16 index;
	int32 amount;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 itemType;
	uint8 identified;
	uint8 damaged;
	uint8 refine;
	struct EQUIPSLOTINFO slot;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ADD_ITEM_TO_STORE, 0x01c4)
#else
struct PACKET_ZC_ADD_ITEM_TO_STORE {
	int16 packetType;
	int16 index;
	int32 amount;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 identified;
	uint8 damaged;
	uint8 refine;
	struct EQUIPSLOTINFO slot;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ADD_ITEM_TO_STORE, 0x00f4)
#endif

struct PACKET_ZC_MVP_GETTING_ITEM {
	int16 packetType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_ZC_ACK_TOUSESKILL {
	int16 packetType;
	uint16 skillId;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	int32 btype;
	uint32 itemId;
#else
	int16 btype;
	uint16 itemId;
#endif
	uint8 flag;
	uint8 cause;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_TOUSESKILL, 0x0110)

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_ADD_ITEM_TO_CART {
	int16 packetType;
	int16 index;
	int32 amount;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 itemType;
	uint8 identified;
	uint8 damaged;
	struct EQUIPSLOTINFO slot;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
	uint8 refine;
	uint8 grade;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ADD_ITEM_TO_CART, 0x0b45);
#elif PACKETVER_MAIN_NUM >= 20140813 || PACKETVER_RE_NUM >= 20140402 || defined(PACKETVER_ZERO)
struct PACKET_ZC_ADD_ITEM_TO_CART {
	int16 packetType;
	int16 index;
	int32 amount;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 itemType;
	uint8 identified;
	uint8 damaged;
	uint8 refine;
	struct EQUIPSLOTINFO slot;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ADD_ITEM_TO_CART, 0x0a0b);
// [4144] this version unconfirmed
#elif PACKETVER >= 5
struct PACKET_ZC_ADD_ITEM_TO_CART {
	int16 packetType;
	int16 index;
	int32 amount;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 itemType;
	uint8 identified;
	uint8 damaged;
	uint8 refine;
	struct EQUIPSLOTINFO slot;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ADD_ITEM_TO_CART, 0x01c5);
#else
struct PACKET_ZC_ADD_ITEM_TO_CART {
	int16 packetType;
	int16 index;
	int32 amount;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 identified;
	uint8 damaged;
	uint8 refine;
	struct EQUIPSLOTINFO slot;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ADD_ITEM_TO_CART, 0x0124);
#endif

struct PACKET_CZ_REQMAKINGITEM {
	int16 packetType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
	uint32 material[3];
#else
	uint16 itemId;
	uint16 material[3];
#endif
} __attribute__((packed));

struct PACKET_ZC_ACK_REQMAKINGITEM {
	int16 packetType;
	int16 result;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_ZC_FEED_PET {
	int16 packetType;
	uint8 result;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_ZC_FEED_MER {
	int16 packetType;
	uint8 result;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_ZC_USE_ITEM_ACK {
	int16 packetType;
	int16 index;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
	uint32 AID;
#elif PACKETVER >= 3
	uint16 itemId;
	uint32 AID;
#endif
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
	uint8 result;
} __attribute__((packed));

struct PACKET_ZC_SPRITE_CHANGE {
	int16 packetType;
	uint32 AID;
	uint8 type;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 val;
	uint32 val2;
#elif PACKETVER >= 4
	uint16 val;
	uint16 val2;
#else
	uint8 val;
#endif
} __attribute__((packed));

// TODO put struct under #ifdef/#elif
// [4144] dates unconfirmed
struct PACKET_ZC_ADD_EXCHANGE_ITEM {
	int16 packetType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
	uint8 itemType;
	int32 amount;
#elif PACKETVER >= 20100223
	uint16 itemId;
	uint8 itemType;
	int32 amount;
#else
	int32 amount;
	uint16 itemId;
#endif
	uint8 identified;
	uint8 damaged;
#if !(PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024)
	uint8 refine;
#endif  // !(PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024)
	struct EQUIPSLOTINFO slot;
#if PACKETVER >= 20150226
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
#endif
#if PACKETVER_MAIN_NUM >= 20161102 || PACKETVER_RE_NUM >= 20161026 || defined(PACKETVER_ZERO)
	uint32 location;
	uint16 look;
#endif  // PACKETVER_MAIN_NUM >= 20161102 || PACKETVER_RE_NUM >= 20161026 || defined(PACKETVER_ZERO)
#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
	uint8 refine;
	uint8 grade;
#endif  // PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
DEFINE_PACKET_HEADER(ZC_ADD_EXCHANGE_ITEM, 0x0b42);
#elif PACKETVER_MAIN_NUM >= 20161102 || PACKETVER_RE_NUM >= 20161026 || defined(PACKETVER_ZERO)
DEFINE_PACKET_HEADER(ZC_ADD_EXCHANGE_ITEM, 0x0a96);
#elif PACKETVER >= 20150226
DEFINE_PACKET_HEADER(ZC_ADD_EXCHANGE_ITEM, 0x0a09);
#elif PACKETVER >= 20100223
DEFINE_PACKET_HEADER(ZC_ADD_EXCHANGE_ITEM, 0x080f);
#else
DEFINE_PACKET_HEADER(ZC_ADD_EXCHANGE_ITEM, 0x00e9);
#endif

struct PACKET_ZC_CASH_TIME_COUNTER {
	int16 packetType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint32 seconds;
} __attribute__((packed));

struct PACKET_ZC_CASH_ITEM_DELETE {
	int16 packetType;
	uint16 index;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_ITEM_PICKUP_PARTY {
	int16 packetType;
	uint32 AID;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 identified;
	uint8 damaged;
	struct EQUIPSLOTINFO slot;
	uint16 location;
	uint8 itemType;
	uint8 refine;
	uint8 grade;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ITEM_PICKUP_PARTY, 0x0b67);
#elif PACKETVER >= 20070731
struct PACKET_ZC_ITEM_PICKUP_PARTY {
	int16 packetType;
	uint32 AID;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 identified;
	uint8 damaged;
	uint8 refine;
	struct EQUIPSLOTINFO slot;
	uint16 location;
	uint8 itemType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ITEM_PICKUP_PARTY, 0x02b8);
#endif

struct PACKET_ZC_UPDATE_ITEM_FROM_BUYING_STORE {
	int16 packetType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
#if PACKETVER >= 20141016
	uint32 zeny;
	uint32 zenyLimit;
	uint32 charId;
	uint32 updateTime;
#else
	uint32 zenyLimit;
#endif
} __attribute__((packed));

struct PACKET_ZC_ACK_WEAPONREFINE {
	int16 packetType;
	int32 result;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20210303 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
// PACKET_ZC_PROPERTY_HOMUN4
struct PACKET_ZC_PROPERTY_HOMUN {
	int16 packetType;
	char name[NAME_LENGTH];
	// Bit field, bit 0 : rename_flag (1 = already renamed), bit 1 : homunc vaporized (1 = true), bit 2 : homunc dead (1 = true)
	uint8 flags;
	uint16 level;
	uint16 hunger;
	uint16 intimacy;
	uint16 atk2;
	uint16 matk;
	uint16 hit;
	uint16 crit;
	uint16 def;
	uint16 mdef;
	uint16 flee;
	uint16 amotion;
	uint32 hp;
	uint32 maxHp;
	uint32 sp;
	uint32 maxSp;
	int64 exp;
	int64 expNext;
	uint16 skillPoints;
	uint16 range;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PROPERTY_HOMUN, 0x0ba4);
#elif PACKETVER_MAIN_NUM >= 20200819 || PACKETVER_RE_NUM >= 20200723
// PACKET_ZC_PROPERTY_HOMUN3
struct PACKET_ZC_PROPERTY_HOMUN {
	int16 packetType;
	char name[NAME_LENGTH];
	// Bit field, bit 0 : rename_flag (1 = already renamed), bit 1 : homunc vaporized (1 = true), bit 2 : homunc dead (1 = true)
	uint8 flags;
	uint16 level;
	uint16 hunger;
	uint16 intimacy;
	uint16 atk2;
	uint16 matk;
	uint16 hit;
	uint16 crit;
	uint16 def;
	uint16 mdef;
	uint16 flee;
	uint16 amotion;
	uint32 hp;
	uint32 maxHp;
	uint32 sp;
	uint32 maxSp;
	uint32 exp;
	uint32 expNext;
	uint16 skillPoints;
	uint16 range;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PROPERTY_HOMUN, 0x0b76);
#elif PACKETVER_MAIN_NUM >= 20190619 || PACKETVER_RE_NUM >= 20190605 || PACKETVER_ZERO_NUM >= 20190626
// PACKET_ZC_PROPERTY_HOMUN3
struct PACKET_ZC_PROPERTY_HOMUN {
	int16 packetType;
	char name[NAME_LENGTH];
	// Bit field, bit 0 : rename_flag (1 = already renamed), bit 1 : homunc vaporized (1 = true), bit 2 : homunc dead (1 = true)
	uint8 flags;
	uint16 level;
	uint16 hunger;
	uint16 intimacy;
	uint16 atk2;
	uint16 matk;
	uint16 hit;
	uint16 crit;
	uint16 def;
	uint16 mdef;
	uint16 flee;
	uint16 amotion;
	uint32 hp;
	uint32 maxHp;
	uint16 sp;
	uint16 maxSp;
	uint32 exp;
	uint32 expNext;
	uint16 skillPoints;
	uint16 range;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PROPERTY_HOMUN, 0x0b2f);
#elif PACKETVER_MAIN_NUM >= 20131230 || PACKETVER_RE_NUM >= 20131230 || defined(PACKETVER_ZERO)
// PACKET_ZC_PROPERTY_HOMUN2
struct PACKET_ZC_PROPERTY_HOMUN {
	int16 packetType;
	char name[NAME_LENGTH];
	// Bit field, bit 0 : rename_flag (1 = already renamed), bit 1 : homunc vaporized (1 = true), bit 2 : homunc dead (1 = true)
	uint8 flags;
	uint16 level;
	uint16 hunger;
	uint16 intimacy;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint16 atk2;
	uint16 matk;
	uint16 hit;
	uint16 crit;
	uint16 def;
	uint16 mdef;
	uint16 flee;
	uint16 amotion;
	uint32 hp;
	uint32 maxHp;
	uint16 sp;
	uint16 maxSp;
	uint32 exp;
	uint32 expNext;
	uint16 skillPoints;
	uint16 range;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PROPERTY_HOMUN, 0x09f7);
#elif PACKETVER_MAIN_NUM >= 20101005 || PACKETVER_RE_NUM >= 20080827 || PACKETVER_SAK_NUM >= 20080618 || defined(PACKETVER_ZERO)
// PACKET_ZC_PROPERTY_HOMUN1
struct PACKET_ZC_PROPERTY_HOMUN {
	int16 packetType;
	char name[NAME_LENGTH];
	// Bit field, bit 0 : rename_flag (1 = already renamed), bit 1 : homunc vaporized (1 = true), bit 2 : homunc dead (1 = true)
	uint8 flags;
	uint16 level;
	uint16 hunger;
	uint16 intimacy;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint16 atk2;
	uint16 matk;
	uint16 hit;
	uint16 crit;
	uint16 def;
	uint16 mdef;
	uint16 flee;
	uint16 amotion;
	uint16 hp;
	uint16 maxHp;
	uint16 sp;
	uint16 maxSp;
	uint32 exp;
	uint32 expNext;
	uint16 skillPoints;
	uint16 range;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PROPERTY_HOMUN, 0x022e);
#endif

struct PACKET_ZC_FAILED_TRADE_BUYING_STORE_TO_SELLER {
	int16 packetType;
	uint16 result;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

#if PACKETVER >= 20191224
struct REPAIRITEM_INFO2 {
	int16 index;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	struct EQUIPSLOTINFO slot;  // unused?
	uint8 refine;  // unused?
	uint8 grade;  // unused?
} __attribute__((packed));
#elif PACKETVER >= 20191106
struct REPAIRITEM_INFO2 {
	int16 index;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 refine;  // unused?
	struct EQUIPSLOTINFO slot;  // unused?
} __attribute__((packed));
#endif  // PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024

struct REPAIRITEM_INFO1 {
	int16 index;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 refine;  // unused?
	struct EQUIPSLOTINFO slot;  // unused?
} __attribute__((packed));

#if PACKETVER >= 20191224
struct PACKET_CZ_REQ_ITEMREPAIR2 {
	int16 packetType;
	struct REPAIRITEM_INFO2 item;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_ITEMREPAIR2, 0x0b66);
#endif  // PACKETVER >= 20191224

struct PACKET_CZ_REQ_ITEMREPAIR1 {
	int16 packetType;
	struct REPAIRITEM_INFO1 item;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_ITEMREPAIR1, 0x01fd);

struct PACKET_CZ_REQ_MAKINGITEM {
	int16 packetType;
	int16 type;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_CZ_SSILIST_ITEM_CLICK {
	int16 packetType;
	uint32 AID;
	uint32 storeId;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_ZC_ACK_SCHEDULER_CASHITEM_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint32 price;
#ifdef ENABLE_CASHSHOP_PREVIEW_PATCH
	uint16 viewSprite;
	uint32 location;
#endif  // ENABLE_CASHSHOP_PREVIEW_PATCH
} __attribute__((packed));

struct PACKET_ZC_ACK_SCHEDULER_CASHITEM {
	int16 packetType;
	int16 packetLength;
	int16 count;
	int16 tabNum;
	struct PACKET_ZC_ACK_SCHEDULER_CASHITEM_sub items[];
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_PC_PURCHASE_MYITEMLIST_sub {
	uint32 price;
	int16 index;
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
	uint8 itemType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 identified;
	uint8 damaged;
	struct EQUIPSLOTINFO slot;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
	uint8 refine;
	uint8 grade;
} __attribute__((packed));
struct PACKET_ZC_PC_PURCHASE_MYITEMLIST {
	int16 packetType;
	int16 packetLength;
	uint32 AID;
	struct PACKET_ZC_PC_PURCHASE_MYITEMLIST_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PC_PURCHASE_MYITEMLIST, 0x0b40);
#else  // PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_PC_PURCHASE_MYITEMLIST_sub {
	uint32 price;
	int16 index;
	int16 amount;
	uint8 itemType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 identified;
	uint8 damaged;
	uint8 refine;
	struct EQUIPSLOTINFO slot;
#if PACKETVER >= 20150226
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
#endif
} __attribute__((packed));
struct PACKET_ZC_PC_PURCHASE_MYITEMLIST {
	int16 packetType;
	int16 packetLength;
	uint32 AID;
	struct PACKET_ZC_PC_PURCHASE_MYITEMLIST_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PC_PURCHASE_MYITEMLIST, 0x0136);
#endif  // PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20210203 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_PC_PURCHASE_ITEMLIST_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint32 price;
	uint32 discountPrice;
	uint8 itemType;
	uint16 viewSprite;
	uint32 location;
} __attribute__((packed));
struct PACKET_ZC_PC_PURCHASE_ITEMLIST {
	int16 packetType;
	int16 packetLength;
	struct PACKET_ZC_PC_PURCHASE_ITEMLIST_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PC_PURCHASE_ITEMLIST, 0x0b77)
#else  // PACKETVER_MAIN_NUM >= 20210203
struct PACKET_ZC_PC_PURCHASE_ITEMLIST_sub {
	uint32 price;
	uint32 discountPrice;
	uint8 itemType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));
struct PACKET_ZC_PC_PURCHASE_ITEMLIST {
	int16 packetType;
	int16 packetLength;
	struct PACKET_ZC_PC_PURCHASE_ITEMLIST_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PC_PURCHASE_ITEMLIST, 0x00c6)
#endif  // PACKETVER_MAIN_NUM >= 20210203

struct PACKET_CZ_PC_PURCHASE_ITEMLIST_sub {
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_CZ_PC_PURCHASE_ITEMLIST {
	int16 packetType;
	int16 packetLength;
	struct PACKET_CZ_PC_PURCHASE_ITEMLIST_sub items[];
} __attribute__((packed));

struct PACKET_CZ_REQ_OPEN_BUYING_STORE_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
	uint32 price;
} __attribute__((packed));

struct PACKET_CZ_REQ_OPEN_BUYING_STORE {
	int16 packetType;
	int16 packetLength;
	uint32 zenyLimit;
	uint8 result;
	char storeName[MESSAGE_SIZE];
	struct PACKET_CZ_REQ_OPEN_BUYING_STORE_sub items[];
} __attribute__((packed));

struct PACKET_ZC_MYITEMLIST_BUYING_STORE_sub {
	uint32 price;
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
	uint8 itemType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_ZC_MYITEMLIST_BUYING_STORE {
	int16 packetType;
	int16 packetLength;
	uint32 AID;
	uint32 zenyLimit;
	struct PACKET_ZC_MYITEMLIST_BUYING_STORE_sub items[];
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_PC_PURCHASE_ITEMLIST_FROMMC_sub {
	uint32 price;
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
	int16 index;
	uint8 itemType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 identified;
	uint8 damaged;
	struct EQUIPSLOTINFO slot;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
	uint32 location;
	uint16 viewSprite;
	uint8 refine;
	uint8 grade;
} __attribute__((packed));

struct PACKET_ZC_PC_PURCHASE_ITEMLIST_FROMMC {
	int16 packetType;
	int16 packetLength;
	uint32 AID;
	uint32 venderId;
	struct PACKET_ZC_PC_PURCHASE_ITEMLIST_FROMMC_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PC_PURCHASE_ITEMLIST_FROMMC, 0x0b3d)
#elif PACKETVER >= 20100105
struct PACKET_ZC_PC_PURCHASE_ITEMLIST_FROMMC_sub {
	uint32 price;
	int32 amount; // [Stingor] int32, comme la variante active
	int16 index;
	uint8 itemType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 identified;
	uint8 damaged;
#if !(PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024)
	uint8 refine;
#endif
	struct EQUIPSLOTINFO slot;
#if PACKETVER >= 20150226
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
#endif
// [4144] date 20160921 not confirmed. Can be bigger or smaller
#if PACKETVER >= 20160921
	uint32 location;
	uint16 viewSprite;
#endif
#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
	uint8 refine;
	uint8 grade;
#endif
} __attribute__((packed));

struct PACKET_ZC_PC_PURCHASE_ITEMLIST_FROMMC {
	int16 packetType;
	int16 packetLength;
	uint32 AID;
// [4144] unconfirmed field
	uint32 venderId;
	struct PACKET_ZC_PC_PURCHASE_ITEMLIST_FROMMC_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PC_PURCHASE_ITEMLIST_FROMMC, 0x0800)
#else
struct PACKET_ZC_PC_PURCHASE_ITEMLIST_FROMMC_sub {
	uint32 price;
	int32 amount; // [Stingor] int32, comme la variante active
	int16 index;
	uint8 itemType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 identified;
	uint8 damaged;
	uint8 refine;
	struct EQUIPSLOTINFO slot;
} __attribute__((packed));

struct PACKET_ZC_PC_PURCHASE_ITEMLIST_FROMMC {
	int16 packetType;
	int16 packetLength;
	uint32 AID;
	struct PACKET_ZC_PC_PURCHASE_ITEMLIST_FROMMC_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PC_PURCHASE_ITEMLIST_FROMMC, 0x0133)
#endif

struct PACKET_ZC_ACK_ITEMLIST_BUYING_STORE_sub {
	uint32 price;
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
	uint8 itemType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_ZC_ACK_ITEMLIST_BUYING_STORE {
	int16 packetType;
	int16 packetLength;
	uint32 AID;
	uint32 storeId;
	uint32 zenyLimit;
	struct PACKET_ZC_ACK_ITEMLIST_BUYING_STORE_sub items[];
} __attribute__((packed));

struct PACKET_CZ_REQ_TRADE_BUYING_STORE_sub {
	int16 index;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
} __attribute__((packed));

struct PACKET_CZ_REQ_TRADE_BUYING_STORE {
	int16 packetType;
	int16 packetLength;
	uint32 AID;
	uint32 storeId;
	struct PACKET_CZ_REQ_TRADE_BUYING_STORE_sub items[];
} __attribute__((packed));

struct PACKET_ZC_MAKABLEITEMLIST_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
	uint32 material[3];
#else
	uint16 itemId;
	uint16 material[3];
#endif
} __attribute__((packed));

struct PACKET_ZC_MAKABLEITEMLIST {
	int16 packetType;
	int16 packetLength;
	struct PACKET_ZC_MAKABLEITEMLIST_sub items[];
} __attribute__((packed));

struct PACKET_ZC_MAKINGARROW_LIST_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_ZC_MAKINGARROW_LIST {
	int16 packetType;
	int16 packetLength;
	struct PACKET_ZC_MAKINGARROW_LIST_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MAKINGARROW_LIST, 0x01ad);

struct PACKET_ZC_SKILL_SELECT_REQUEST {
	int16 packetType;
	int16 packetLength;
	int32 flag; //< 0 = old code compatibility; 1 = Auto Shadow Spell; same value is received in CZ_SKILL_SELECT_RESPONSE
	int16 skillIds[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SKILL_SELECT_REQUEST, 0x0442);

struct PACKET_CZ_SKILL_SELECT_RESPONSE {
	int16 packetType;
	int32 flag; //< currently unused, matches ZC_SKILL_SELECT_REQUEST.flag
	int16 selectedSkillId;
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
#define REPAIRITEM_INFO REPAIRITEM_INFO2
struct PACKET_ZC_REPAIRITEMLIST {
	int16 packetType;
	int16 packetLength;
	struct REPAIRITEM_INFO items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_REPAIRITEMLIST, 0x0b65);
#else  // PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
#define REPAIRITEM_INFO REPAIRITEM_INFO1
struct PACKET_ZC_REPAIRITEMLIST {
	int16 packetType;
	int16 packetLength;
	struct REPAIRITEM_INFO items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_REPAIRITEMLIST, 0x01fc);
#endif  // PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024

struct PACKET_ZC_NOTIFY_WEAPONITEMLIST_sub {
	int16 index;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 refine;  // unused?
	struct EQUIPSLOTINFO slot;  // unused?
} __attribute__((packed));

struct PACKET_ZC_NOTIFY_WEAPONITEMLIST {
	int16 packetType;
	int16 packetLength;
	struct PACKET_ZC_NOTIFY_WEAPONITEMLIST_sub items[];
} __attribute__((packed));

struct PACKET_ZC_MAKINGITEM_LIST_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_ZC_MAKINGITEM_LIST {
	int16 packetType;
	int16 packetLength;
	uint16 makeItem;
	struct PACKET_ZC_MAKINGITEM_LIST_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MAKINGITEM_LIST, 0x025a);

struct PACKET_ZC_PC_CASH_POINT_ITEMLIST_sub {
	uint32 price;
	uint32 discountPrice;
	uint8 itemType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
#ifdef ENABLE_OLD_CASHSHOP_PREVIEW_PATCH
	uint16 viewSprite;
	uint32 location;
	uint8 unused[6];
#endif  // ENABLE_OLD_CASHSHOP_PREVIEW_PATCH
} __attribute__((packed));

struct PACKET_ZC_PC_CASH_POINT_ITEMLIST {
	int16 packetType;
	int16 packetLength;
	uint32 cashPoints;
#if PACKETVER >= 20070711
	uint32 kafraPoints;
#endif
	struct PACKET_ZC_PC_CASH_POINT_ITEMLIST_sub items[];
} __attribute__((packed));

struct PACKET_CZ_PC_BUY_CASH_POINT_ITEM_sub {
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_CZ_PC_BUY_CASH_POINT_ITEM {
	int16 packetType;
#if PACKETVER >= 20101116
	int16 packetLength;
	uint32 kafraPoints;
	uint16 count;
	struct PACKET_CZ_PC_BUY_CASH_POINT_ITEM_sub items[];
#else
	uint16 itemId;
	uint16 amount;
#if PACKETVER >= 20070711
	uint32 kafraPoints;
#endif
#endif
} __attribute__((packed));

struct PACKET_CZ_SEARCH_STORE_INFO_item {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));

struct PACKET_CZ_SEARCH_STORE_INFO {
	int16 packetType;
	int16 packetLength;
	uint8 searchType;
	uint32 maxPrice;
	uint32 minPrice;
	uint8 itemsCount;
	uint8 cardsCount;
	struct PACKET_CZ_SEARCH_STORE_INFO_item items[];  // items[itemCount]
/*
	struct PACKET_CZ_SEARCH_STORE_INFO_item cards[cardCount];
*/
} __attribute__((packed));

struct PACKET_ZC_SEARCH_STORE_INFO_FAILED {
	int16 packetType;
	uint8 reason;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SEARCH_STORE_INFO_FAILED, 0x837);

struct PACKET_ZC_OPEN_SEARCH_STORE_INFO {
	int16 packetType;
	uint16 effect;
#if PACKETVER_MAIN_NUM >= 20100701 || PACKETVER_RE_NUM >= 20100701 || defined(PACKETVER_ZERO)
	uint8 remainingUses;
#endif
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_OPEN_SEARCH_STORE_INFO, 0x83a);

struct PACKET_ZC_SSILIST_ITEM_CLICK_ACK {
	int16 packetType;
	int16 x;
	int16 y;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SSILIST_ITEM_CLICK_ACK, 0x83d);

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_SEARCH_STORE_INFO_ACK_sub {
	uint32 storeId;
	uint32 AID;
	char shopName[MESSAGE_SIZE];
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 itemType;
	uint32 price;
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
	struct EQUIPSLOTINFO slot;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
	uint8 refine;
	uint8 grade;
} __attribute__((packed));

struct PACKET_ZC_SEARCH_STORE_INFO_ACK {
	int16 packetType;
	int16 packetLength;
	uint8 firstPage;
	uint8 nextPage;
	uint8 usesCount;
	struct PACKET_ZC_SEARCH_STORE_INFO_ACK_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SEARCH_STORE_INFO_ACK, 0x0b64);
#elif PACKETVER_MAIN_NUM >= 20100817 || PACKETVER_RE_NUM >= 20100706 || defined(PACKETVER_ZERO)
struct PACKET_ZC_SEARCH_STORE_INFO_ACK_sub {
	uint32 storeId;
	uint32 AID;
	char shopName[MESSAGE_SIZE];
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint8 itemType;
	uint32 price;
	int32 amount; // [Stingor] int32, comme la variante active
	uint8 refine;
	struct EQUIPSLOTINFO slot;
#if PACKETVER >= 20150226
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
#endif
} __attribute__((packed));

struct PACKET_ZC_SEARCH_STORE_INFO_ACK {
	int16 packetType;
	int16 packetLength;
	uint8 firstPage;
	uint8 nextPage;
	uint8 usesCount;
	struct PACKET_ZC_SEARCH_STORE_INFO_ACK_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SEARCH_STORE_INFO_ACK, 0x0836);
#endif  // PACKETVER_MAIN_NUM >= 20100817 || PACKETVER_RE_NUM >= 20100706 || defined(PACKETVER_ZERO)


/* Achievement System */
struct ach_list_info {
	uint32 ach_id;
	uint8 completed;
	uint32 objective[MAX_ACHIEVEMENT_OBJECTIVES];
	uint32 completed_at;
	uint8 reward;
} __attribute__((packed));

struct packet_achievement_list {
	uint16 packet_id;
	uint16 packet_len;
	uint32 total_achievements;
	uint32 total_points;
	uint16 rank;
	uint32 current_rank_points;
	uint32 next_rank_points;
	struct ach_list_info ach[MAX_ACHIEVEMENT_DB];
} __attribute__((packed));

struct packet_achievement_update {
	uint16 packet_id;
	uint32 total_points;
	uint16 rank;
	uint32 current_rank_points;
	uint32 next_rank_points;
	struct ach_list_info ach;
} __attribute__((packed));

struct packet_achievement_reward_ack {
	uint16 packet_id;
	uint8 failed;
	uint32 ach_id;
} __attribute__((packed));

// Name Packet ZC_ACK_REQNAME
struct packet_reqname_ack {
	uint16 packet_id;
	int32 gid;
	char name[NAME_LENGTH];
} __attribute__((packed));

// ZC_ACK_REQNAMEALL / ZC_ACK_REQNAMEALL2
#if PACKETVER_MAIN_NUM >= 20150225 || PACKETVER_RE_NUM >= 20141126 || defined(PACKETVER_ZERO)
struct PACKET_ZC_ACK_REQNAMEALL {
	uint16 packet_id;
	int32 gid;
	char name[NAME_LENGTH];
	char party_name[NAME_LENGTH];
	char guild_name[NAME_LENGTH];
	char position_name[NAME_LENGTH];
	int32 title_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_REQNAMEALL, 0x0a30);
#else
struct PACKET_ZC_ACK_REQNAMEALL {
	uint16 packet_id;
	int32 gid;
	char name[NAME_LENGTH];
	char party_name[NAME_LENGTH];
	char guild_name[NAME_LENGTH];
	char position_name[NAME_LENGTH];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_REQNAMEALL, 0x0195);
#endif

#if PACKETVER_MAIN_NUM >= 20180207 || PACKETVER_RE_NUM >= 20171129 || PACKETVER_ZERO_NUM >= 20171130
struct PACKET_ZC_ACK_REQNAMEALL_NPC {
	uint16 packet_id;
	int32 gid;
	int32 groupId;
	char name[NAME_LENGTH];
	char title[NAME_LENGTH];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_REQNAMEALL_NPC, 0x0adf);
#else
struct PACKET_ZC_ACK_REQNAMEALL_NPC {
	uint16 packet_id;
	int32 gid;
	char name[NAME_LENGTH];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_REQNAMEALL_NPC, 0x0095);
#endif

struct PACKET_ZC_OVERWEIGHT_PERCENT {
	int16 packetType;
	uint32 percent;
} __attribute__((packed));

struct PACKET_ZC_WARPLIST_sub {
	char map[MAP_NAME_LENGTH_EXT];
} __attribute__((packed));

struct PACKET_ZC_WARPLIST {
	int16 packetType;
#if PACKETVER_MAIN_NUM >= 20170502 || PACKETVER_RE_NUM >= 20170419 || defined(PACKETVER_ZERO)
	int16 packetLength;
	uint16 skillId;
	struct PACKET_ZC_WARPLIST_sub maps[];
#else
	uint16 skillId;
	struct PACKET_ZC_WARPLIST_sub maps[4];
#endif
} __attribute__((packed));

struct PACKET_ZC_GROUP_ISALIVE {
	int16 packetType;
	uint32 AID;
	uint8 isDead;
} __attribute__((packed));

struct PACKET_ZC_GUILD_POSITION {
	int16 packetType;
	int16 packetLength;
	uint32 AID;
	char position[];
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20161214 || PACKETVER_RE_NUM >= 20161130 || defined(PACKETVER_ZERO)
struct PACKET_ZC_MOVE_ITEM_FAILED {
	int16 packetType;
	int16 itemIndex;
	int16 itemCount;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOVE_ITEM_FAILED, 0x0aa7);
#endif  // PACKETVER_MAIN_NUM >= 20161214 || PACKETVER_RE_NUM >= 20161130 || defined(PACKETVER_ZERO)

#if PACKETVER_MAIN_NUM >= 20161019 || PACKETVER_RE_NUM >= 20160921 || defined(PACKETVER_ZERO)
#define PACKET_ZC_ACK_BAN_GUILD PACKET_ZC_ACK_BAN_GUILD3
#elif PACKETVER >= 20100803
#define PACKET_ZC_ACK_BAN_GUILD PACKET_ZC_ACK_BAN_GUILD2
#else
#define PACKET_ZC_ACK_BAN_GUILD PACKET_ZC_ACK_BAN_GUILD1
#endif

struct PACKET_ZC_ACK_BAN_GUILD1 {
	int16 packetType;
	char name[NAME_LENGTH];
	char reason[40];
	char account_name[NAME_LENGTH];
} __attribute__((packed));

struct PACKET_ZC_ACK_BAN_GUILD2 {
	int16 packetType;
	char name[NAME_LENGTH];
	char reason[40];
} __attribute__((packed));

struct PACKET_ZC_ACK_BAN_GUILD3 {
	int16 packetType;
	char reason[40];
	uint32 GID;
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20161019 || PACKETVER_RE_NUM >= 20160921 || defined(PACKETVER_ZERO)
#define PACKET_ZC_ACK_LEAVE_GUILD PACKET_ZC_ACK_LEAVE_GUILD2
#else
#define PACKET_ZC_ACK_LEAVE_GUILD PACKET_ZC_ACK_LEAVE_GUILD1
#endif

struct PACKET_ZC_ACK_LEAVE_GUILD1 {
	int16 packetType;
	char name[NAME_LENGTH];
	char reason[40];
} __attribute__((packed));

struct PACKET_ZC_ACK_LEAVE_GUILD2 {
	int16 packetType;
	uint32 GID;
	char reason[40];
} __attribute__((packed));

struct PACKET_CZ_MEMORIALDUNGEON_COMMAND {
	int16 packetType;
	int32 command;
} __attribute__((packed));

struct PACKET_ZC_REMOVE_EFFECT {
	int16 packetType;
	uint32 aid;
	uint32 effectId;
} __attribute__((packed));

#if PACKETVER >= 20160525
struct PACKET_ZC_VIEW_CAMERAINFO {
	int16 packetType;
	int8 action;
	float range;
	float rotation;
	float latitude;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_VIEW_CAMERAINFO, 0x0a78);
#endif

#if PACKETVER >= 20160525
struct PACKET_CZ_VIEW_CAMERAINFO {
	int16 packetType;
	int8 action;
	float range;
	float rotation;
	float latitude;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_VIEW_CAMERAINFO, 0x0a77);
#endif

#if PACKETVER_MAIN_NUM >= 20181128 || PACKETVER_RE_NUM >= 20181031
// PACKET_ZC_AUTOSPELLLIST2
struct PACKET_ZC_AUTOSPELLLIST {
	int16 packetType;
	int16 packetLength;
	int skills[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_AUTOSPELLLIST, 0x0afb);
#elif PACKETVER_MAIN_NUM >= 20090406 || defined(PACKETVER_RE) || defined(PACKETVER_ZERO) || PACKETVER_SAK_NUM >= 20080618
// PACKET_ZC_AUTOSPELLLIST1
struct PACKET_ZC_AUTOSPELLLIST {
	int16 packetType;
	int skills[7];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_AUTOSPELLLIST, 0x01cd);
#endif

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_CHANGE_ITEM_OPTION {
	int16 packetType;
	int16 index;
	int8 isDamaged;
	struct EQUIPSLOTINFO slot;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
	uint8 refiningLevel;
	uint8 grade;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_CHANGE_ITEM_OPTION, 0x0b43);
#elif PACKETVER_MAIN_NUM >= 20181017 || PACKETVER_RE_NUM >= 20181017 || PACKETVER_ZERO_NUM >= 20181024
struct PACKET_ZC_CHANGE_ITEM_OPTION {
	int16 packetType;
	int16 index;
	int8 isDamaged;
	int16 refiningLevel;
	struct EQUIPSLOTINFO slot;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_CHANGE_ITEM_OPTION, 0x0b13);
#elif PACKETVER_MAIN_NUM >= 20170726 || PACKETVER_RE_NUM >= 20170621 || defined(PACKETVER_ZERO)
struct PACKET_ZC_CHANGE_ITEM_OPTION {
	int16 packetType;
	int16 index;
	int16 refiningLevel;
	struct EQUIPSLOTINFO slot;
	struct ItemOptions option_data[MAX_ITEM_OPTIONS];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_CHANGE_ITEM_OPTION, 0x0ab9);
#endif  // PACKETVER_MAIN_NUM >= 20181017 || PACKETVER_RE_NUM >= 20181017 || PACKETVER_ZERO_NUM >= 20181024

#if PACKETVER_MAIN_NUM >= 20160831 || PACKETVER_RE_NUM >= 20151118 || defined(PACKETVER_ZERO)
struct PACKET_ZC_UPDATE_CARDSLOT {
	int16 packetType;
	int16 wearState;
	int16 cardSlot;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	int32 itemId;
#else
	int16 itemId;
#endif
	int8 equipFlag;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_UPDATE_CARDSLOT, 0x0a3f);
#endif  // PACKETVER_MAIN_NUM >= 20160831 || PACKETVER_RE_NUM >= 20151118 || defined(PACKETVER_ZERO)

#if PACKETVER_MAIN_NUM >= 20170830 || PACKETVER_RE_NUM >= 20170830 || defined(PACKETVER_ZERO)
struct PACKET_ZC_DEBUGMSG {
	int16 packetType;
	int16 packetLength;
	int32 color;
	char message[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_DEBUGMSG, 0x0adb);
#endif

#if PACKETVER_MAIN_NUM >= 20181002 || PACKETVER_RE_NUM >= 20181002 || PACKETVER_ZERO_NUM >= 20181010
struct PACKET_CZ_USE_SKILL_START {
	int16 packetType;
	int16 skillId;
	int16 skillLv;
	uint32 targetId;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_USE_SKILL_START, 0x0b10);

struct PACKET_CZ_USE_SKILL_END {
	int16 packetType;
	int16 skillId;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_USE_SKILL_END, 0x0b11);
#endif

#if PACKETVER_MAIN_NUM >= 20181219 || PACKETVER_RE_NUM >= 20181219 || PACKETVER_ZERO_NUM >= 20181212
struct PACKET_ZC_EXTEND_BODYITEM_SIZE {
	int16 packetType;
	int16 expansionSize;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_EXTEND_BODYITEM_SIZE, 0x0b18);
#endif

#if PACKETVER_MAIN_NUM >= 20181219 || PACKETVER_RE_NUM >= 20181219 || PACKETVER_ZERO_NUM >= 20181212
struct PACKET_ZC_ACK_OPEN_MSGBOX_EXTEND_BODYITEM_SIZE {
	int16 packetType;
	uint8 result;
	uint32 itemId;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_OPEN_MSGBOX_EXTEND_BODYITEM_SIZE, 0x0b15);
#endif

#if PACKETVER_MAIN_NUM >= 20181219 || PACKETVER_RE_NUM >= 20181219 || PACKETVER_ZERO_NUM >= 20181212
struct PACKET_ZC_ACK_EXTEND_BODYITEM_SIZE {
	int16 packetType;
	uint8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_EXTEND_BODYITEM_SIZE, 0x0b17);
#endif

#if PACKETVER_MAIN_NUM >= 20181031 || PACKETVER_RE_NUM >= 20181031 || PACKETVER_ZERO_NUM >= 20181114
struct PACKET_CZ_REQ_OPEN_MSGBOX_EXTEND_BODYITEM_SIZE {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_OPEN_MSGBOX_EXTEND_BODYITEM_SIZE, 0x0b14);
#endif

#if PACKETVER_MAIN_NUM >= 20181031 || PACKETVER_RE_NUM >= 20181031 || PACKETVER_ZERO_NUM >= 20181114
struct PACKET_CZ_REQ_EXTEND_BODYITEM_SIZE {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_EXTEND_BODYITEM_SIZE, 0x0b16);
#endif

#if PACKETVER_MAIN_NUM >= 20181031 || PACKETVER_RE_NUM >= 20181031 || PACKETVER_ZERO_NUM >= 20181114
struct PACKET_CZ_CLOSE_MSGBOX_EXTEND_BODYITEM_SIZE {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_CLOSE_MSGBOX_EXTEND_BODYITEM_SIZE, 0x0b19);
#endif

struct PACKET_CZ_REQ_REMAINTIME {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_REMAINTIME, 0x01c0);

struct PACKET_CZ_PARTY_CONFIG {
	int16 packetType;
	uint8 refuseInvite;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_PARTY_CONFIG, 0x02c8);

#if PACKETVER_MAIN_NUM >= 20210203 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_NPC_BARTER_MARKET_ITEMINFO_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 nameid;
#else
	uint16 nameid;
#endif
	uint8 type;
	uint32 amount;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 currencyNameid;
#else
	uint16 currencyNameid;
#endif
	uint32 currencyAmount;
	uint32 weight;
	uint32 index;
	uint16 viewSprite;
	uint32 location;
} __attribute__((packed));
struct PACKET_ZC_NPC_BARTER_MARKET_ITEMINFO {
	int16 packetType;
	int16 packetLength;
	struct PACKET_ZC_NPC_BARTER_MARKET_ITEMINFO_sub list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NPC_BARTER_MARKET_ITEMINFO, 0x0b78);
#elif PACKETVER_MAIN_NUM >= 20190116 || PACKETVER_RE_NUM >= 20190116 || PACKETVER_ZERO_NUM >= 20181226
struct PACKET_ZC_NPC_BARTER_MARKET_ITEMINFO_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 nameid;
#else
	uint16 nameid;
#endif
	uint8 type;
	uint32 amount;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 currencyNameid;
#else
	uint16 currencyNameid;
#endif
	uint32 currencyAmount;
	uint32 weight;
	uint32 index;
} __attribute__((packed));
struct PACKET_ZC_NPC_BARTER_MARKET_ITEMINFO {
	int16 packetType;
	int16 packetLength;
	struct PACKET_ZC_NPC_BARTER_MARKET_ITEMINFO_sub list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NPC_BARTER_MARKET_ITEMINFO, 0x0b0e);
#endif

#if PACKETVER_MAIN_NUM >= 20190116 || PACKETVER_RE_NUM >= 20190116 || PACKETVER_ZERO_NUM >= 20181226
struct PACKET_CZ_NPC_BARTER_MARKET_CLOSE {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_NPC_BARTER_MARKET_CLOSE, 0x0b12);
#endif

#if PACKETVER_MAIN_NUM >= 20190116 || PACKETVER_RE_NUM >= 20190116 || PACKETVER_ZERO_NUM >= 20181226
struct PACKET_CZ_NPC_BARTER_MARKET_PURCHASE_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint32 amount;
	uint16 invIndex;
	uint32 shopIndex;
} __attribute__((packed));

struct PACKET_CZ_NPC_BARTER_MARKET_PURCHASE {
	int16 packetType;
	int16 packetLength;
	struct PACKET_CZ_NPC_BARTER_MARKET_PURCHASE_sub list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_NPC_BARTER_MARKET_PURCHASE, 0x0b0f);
#endif

#if PACKETVER_MAIN_NUM >= 20181212 || PACKETVER_RE_NUM >= 20181212 ||  PACKETVER_ZERO_NUM >= 20190130
struct PACKET_ZC_USESKILL_ACK {
	int16 packetType;
	uint32 srcId;
	uint32 dstId;
	uint16 x;
	uint16 y;
	uint16 skillId;
	uint32 element;
	uint32 delayTime;
	uint8 disposable;
	uint32 attackMT;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_USESKILL_ACK, 0x0b1a);
#elif PACKETVER_MAIN_NUM >= 20091124 || PACKETVER_RE_NUM >= 20091124 || defined(PACKETVER_ZERO)
struct PACKET_ZC_USESKILL_ACK {
	int16 packetType;
	uint32 srcId;
	uint32 dstId;
	uint16 x;
	uint16 y;
	uint16 skillId;
	uint32 element;
	uint32 delayTime;
	uint8 disposable;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_USESKILL_ACK, 0x07fb);
#else
struct PACKET_ZC_USESKILL_ACK {
	int16 packetType;
	uint32 srcId;
	uint32 dstId;
	uint16 x;
	uint16 y;
	uint16 skillId;
	uint32 element;
	uint32 delayTime;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_USESKILL_ACK, 0x013e);
#endif

#if PACKETVER_MAIN_NUM >= 20090406 || PACKETVER_RE_NUM >= 20090408 || PACKETVER_SAK_NUM >= 20090408 || defined(PACKETVER_ZERO)
struct PACKET_CZ_CLIENT_VERSION {
	int16 packetType;
	uint32 clientVersion;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_CLIENT_VERSION, 0x044a);
#endif

#if PACKETVER_MAIN_NUM >= 20190227 || PACKETVER_RE_NUM >= 20190220 || PACKETVER_ZERO_NUM >= 20190220
struct PACKET_CZ_PING_LIVE {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_PING_LIVE, 0x0b1c);
#endif

#if PACKETVER_MAIN_NUM >= 20190227 || PACKETVER_RE_NUM >= 20190220 || PACKETVER_ZERO_NUM >= 20190220
struct PACKET_ZC_PING_LIVE {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PING_LIVE, 0x0b1d);
#endif

#if PACKETVER >= 20160622
struct PACKET_CZ_CMD_RESETCOOLTIME {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_CMD_RESETCOOLTIME, 0x0a88);
#endif

#if PACKETVER >= 20151104
struct PACKET_CZ_CLOSE_UI_STYLINGSHOP {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_CLOSE_UI_STYLINGSHOP, 0x0a48);
#endif

#if PACKETVER_MAIN_NUM >= 20190403 || PACKETVER_RE_NUM >= 20190320 || PACKETVER_ZERO_NUM >= 20190410
struct PACKET_ZC_NOTIFY_ACTORINIT {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_ACTORINIT, 0x0b1b);
#endif

#if PACKETVER_MAIN_NUM >= 20070911 || defined(PACKETVER_RE) || PACKETVER_AD_NUM >= 20070911 || PACKETVER_SAK_NUM >= 20070904 || defined(PACKETVER_ZERO)
struct PACKET_ZC_PARTY_CONFIG {
	int16 packetType;
	uint8 denyPartyInvites;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PARTY_CONFIG, 0x02c9);
#endif

struct PACKET_ZC_ROLE_CHANGE {
	int16 packetType;
	int32 flag;
	char name[NAME_LENGTH];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ROLE_CHANGE, 0x00e1);

#if PACKETVER >= 20200902
struct PACKET_ZC_BAN_LIST_sub {
	int char_id;
	char message[40];
	char char_name[NAME_LENGTH];
} __attribute__((packed));

struct PACKET_ZC_BAN_LIST {
	int16 packetType;
	uint16 packetLen;
	struct PACKET_ZC_BAN_LIST_sub chars[];
} __attribute__((packed));

DEFINE_PACKET_HEADER(ZC_BAN_LIST, 0x0b7c);
#elif PACKETVER_MAIN_NUM >= 20161019 || PACKETVER_RE_NUM >= 20160921 || defined(PACKETVER_ZERO)
struct PACKET_ZC_BAN_LIST_sub {
	int char_id;
	char message[40];
} __attribute__((packed));

struct PACKET_ZC_BAN_LIST {
	int16 packetType;
	uint16 packetLen;
	struct PACKET_ZC_BAN_LIST_sub chars[];
} __attribute__((packed));

DEFINE_PACKET_HEADER(ZC_BAN_LIST, 0x0a87);
// version unconfirmed
#elif PACKETVER >= 20100803
struct PACKET_ZC_BAN_LIST_sub {
	char char_name[NAME_LENGTH];
	char message[40];
} __attribute__((packed));

struct PACKET_ZC_BAN_LIST {
	int16 packetType;
	uint16 packetLen;
	struct PACKET_ZC_BAN_LIST_sub chars[];
} __attribute__((packed));

DEFINE_PACKET_HEADER(ZC_BAN_LIST, 0x0163);
#else
struct PACKET_ZC_BAN_LIST_sub {
	char char_name[NAME_LENGTH];
	char account_name[NAME_LENGTH];
	char message[40];
} __attribute__((packed));

struct PACKET_ZC_BAN_LIST {
	int16 packetType;
	uint16 packetLen;
	struct PACKET_ZC_BAN_LIST_sub chars[];
} __attribute__((packed));

DEFINE_PACKET_HEADER(ZC_BAN_LIST, 0x0163);
#endif

#if PACKETVER_MAIN_NUM >= 20141008 || PACKETVER_RE_NUM >= 20140903 || defined(PACKETVER_ZERO)
struct PACKET_ZC_ACK_CLOSE_ROULETTE {
	int16 packetType;
	uint8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_CLOSE_ROULETTE, 0x0a1e);
#endif

#if PACKETVER_MAIN_NUM >= 20120314 || PACKETVER_RE_NUM >= 20120221 || defined(PACKETVER_ZERO)
struct PACKET_ZC_ACK_MERGE_ITEM {
	int16 packetType;
	int16 index;
	int32 amount; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
	uint8 reason;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_MERGE_ITEM, 0x096f);
#endif

#if PACKETVER_MAIN_NUM >= 20120314 || PACKETVER_RE_NUM >= 20120221 || defined(PACKETVER_ZERO)
struct PACKET_ZC_MERGE_ITEM_OPEN_sub {
	int16 index;
} __attribute__((packed));

struct PACKET_ZC_MERGE_ITEM_OPEN {
	int16 packetType;
	uint16 packetLen;
	struct PACKET_ZC_MERGE_ITEM_OPEN_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MERGE_ITEM_OPEN, 0x096d);
#endif

#if PACKETVER_MAIN_NUM >= 20101123 || PACKETVER_RE_NUM >= 20120328 || defined(PACKETVER_ZERO)
struct PACKET_ZC_SE_PC_BUY_CASHITEM_RESULT {
	int16 packetType;
	uint32 itemId;  // unused
	uint16 result;
	uint32 cashPoints;
	uint32 kafraPoints;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SE_PC_BUY_CASHITEM_RESULT, 0x0849);
#endif

#if PACKETVER_MAIN_NUM >= 20161130 || PACKETVER_RE_NUM >= 20161109 || defined(PACKETVER_ZERO)
struct PACKET_ZC_OPEN_REFINING_UI {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_OPEN_REFINING_UI, 0x0aa0);
#endif

#if PACKETVER_MAIN_NUM >= 20161005 || PACKETVER_RE_NUM >= 20161005 || defined(PACKETVER_ZERO)
struct PACKET_CZ_REFINING_SELECT_ITEM {
	int16 packetType;
	int16 index;
};
DEFINE_PACKET_HEADER(CZ_REFINING_SELECT_ITEM, 0x0aa1);
#endif

#if PACKETVER_MAIN_NUM >= 20161130 || PACKETVER_RE_NUM >= 20161109 || defined(PACKETVER_ZERO)
struct PACKET_ZC_REFINING_MATERIAL_LIST_SUB {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	int8 chance;
	int32 zeny;
} __attribute__((packed));

struct PACKET_ZC_REFINING_MATERIAL_LIST {
	int16 packetType;
	int16 packetLength;
	int16 itemIndex;
	int8 blacksmithBlessing;
	struct PACKET_ZC_REFINING_MATERIAL_LIST_SUB req[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_REFINING_MATERIAL_LIST, 0x0aa2);
#endif

#if PACKETVER_MAIN_NUM >= 20161005 || PACKETVER_RE_NUM >= 20161005 || defined(PACKETVER_ZERO)
struct PACKET_CZ_REQ_REFINING {
	int16 packetType;
	int16 index;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	int8 blacksmithBlessing;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_REFINING, 0x0aa3);

struct PACKET_CZ_CLOSE_REFINING_UI {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_CLOSE_REFINING_UI, 0x0aa4);
#endif

#if PACKETVER_MAIN_NUM >= 20170906 || PACKETVER_RE_NUM >= 20170830 || defined(PACKETVER_ZERO)
struct PACKET_ZC_BROADCAST_ITEMREFINING_RESULT {
	int16 packetType;
	char name[NAME_LENGTH];
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	int8 refine_level;
	int8 status;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_BROADCAST_ITEMREFINING_RESULT, 0x0ada);
#endif

struct PACKET_ZC_STATUS_CHANGE_ACK {
	int16 packetType;
	uint16 sp;
	uint8 ok;
	uint8 value;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_STATUS_CHANGE_ACK, 0x00bc);

#if PACKETVER_MAIN_NUM >= 20150507 || PACKETVER_RE_NUM >= 20150429 || defined(PACKETVER_ZERO)
struct PACKET_ZC_EQUIPMENT_EFFECT {
	int16 packetType;
	int16 packetLength;
	uint32 aid;
	int8 status;
	uint16 effects[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_EQUIPMENT_EFFECT, 0x0a3b);
#endif

// [4144] this struct updated not in all packets in client
#if PACKETVER_RE_NUM >= 20190807 || PACKETVER_ZERO_NUM >= 20190918
struct SKILLDATA {
	uint16 id;
	int inf;
	uint16 level;
	uint16 sp;
	uint16 range2;
	uint8 upFlag;
	uint16 level2;
} __attribute__((packed));
#else
struct SKILLDATA {
	uint16 id;
	int inf;
	uint16 level;
	uint16 sp;
	uint16 range2;
	char name[NAME_LENGTH];
	uint8 upFlag;
} __attribute__((packed));
#endif

struct PACKET_ZC_ADD_SKILL {
	int16 packetType;
	struct SKILLDATA skill;
} __attribute__((packed));
#if PACKETVER_RE_NUM >= 20190807 || PACKETVER_ZERO_NUM >= 20190918
DEFINE_PACKET_HEADER(ZC_ADD_SKILL, 0x0b31);
#else
DEFINE_PACKET_HEADER(ZC_ADD_SKILL, 0x0111);
#endif

struct PACKET_ZC_SKILLINFO_LIST {
	int16 packetType;
	int16 packetLength;
	struct SKILLDATA skills[];
} __attribute__((packed));
#if PACKETVER_RE_NUM >= 20190807 || PACKETVER_ZERO_NUM >= 20190918
DEFINE_PACKET_HEADER(ZC_SKILLINFO_LIST, 0x0b32);
#else
DEFINE_PACKET_HEADER(ZC_SKILLINFO_LIST, 0x010f);
#endif

#if PACKETVER_RE_NUM >= 20190807 || PACKETVER_ZERO_NUM >= 20190918
struct PACKET_ZC_SKILLINFO_UPDATE2 {
	int16 packetType;
	uint16 id;
	int32 inf;
	uint16 level;
	uint16 sp;
	uint16 range2;
	uint8 upFlag;
	uint16 level2;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SKILLINFO_UPDATE2, 0x0b33);
#else
struct PACKET_ZC_SKILLINFO_UPDATE2 {
	int16 packetType;
	uint16 id;
	int32 inf;
	uint16 level;
	uint16 sp;
	uint16 range2;
	uint8 upFlag;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SKILLINFO_UPDATE2, 0x07e1);
#endif

struct PACKET_ZC_NPC_MARKET_PURCHASE_RESULT_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 ITID;
#else
	uint16 ITID;
#endif
	int32 qty; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
	uint32 price;
} __attribute__((packed));

#if PACKETVER_MAIN_NUM >= 20190807 || PACKETVER_RE_NUM >= 20190807 || PACKETVER_ZERO_NUM >= 20190814
struct PACKET_ZC_NPC_MARKET_PURCHASE_RESULT {
	int16 PacketType;
	int16 PacketLength;
	uint16 result;
	struct PACKET_ZC_NPC_MARKET_PURCHASE_RESULT_sub list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NPC_MARKET_PURCHASE_RESULT, 0x0b4e);
#elif PACKETVER_MAIN_NUM >= 20131120 || PACKETVER_RE_NUM >= 20130911 || defined(PACKETVER_ZERO)
struct PACKET_ZC_NPC_MARKET_PURCHASE_RESULT {
	int16 PacketType;
	int16 PacketLength;
	uint8 result;
	struct PACKET_ZC_NPC_MARKET_PURCHASE_RESULT_sub list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NPC_MARKET_PURCHASE_RESULT, 0x09d7);
#endif

struct PACKET_ZC_TALKBOX_CHATCONTENTS {
	int16 PacketType;
	uint32 aid;
	char message[TALKBOX_MESSAGE_SIZE];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_TALKBOX_CHATCONTENTS, 0x0191);

#if PACKETVER_MAIN_NUM >= 20190731 || PACKETVER_RE_NUM >= 20190717 || PACKETVER_ZERO_NUM >= 20190814
struct PACKET_ZC_GUILD_AGIT_INFO {
	int16 packetType;
	int16 packetLength;
	int8 castle_list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_GUILD_AGIT_INFO, 0x0b27);
#endif

#if PACKETVER_MAIN_NUM >= 20190522 || PACKETVER_RE_NUM >= 20190522 || PACKETVER_ZERO_NUM >= 20190515
struct PACKET_CZ_REQ_MOVE_GUILD_AGIT {
	int16 packetType;
	int8 castle_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_MOVE_GUILD_AGIT, 0x0b28);
#endif

#if PACKETVER_MAIN_NUM >= 20190731 || PACKETVER_RE_NUM >= 20190717 || PACKETVER_ZERO_NUM >= 20190814
struct PACKET_ZC_REQ_ACK_MOVE_GUILD_AGIT {
	int16 packetType;
	int16 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_REQ_ACK_MOVE_GUILD_AGIT, 0x0b2e);
#endif

#if PACKETVER_MAIN_NUM >= 20190731 || PACKETVER_RE_NUM >= 20190717 || PACKETVER_ZERO_NUM >= 20190814
struct PACKET_ZC_REQ_ACK_AGIT_INVESTMENT {
	int16 packetType;
	int8 castle_id;
	int32 economy;
	int32 defense;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_REQ_ACK_AGIT_INVESTMENT, 0x0b2d);
#endif

#if PACKETVER_MAIN_NUM >= 20190522 || PACKETVER_RE_NUM >= 20190522 || PACKETVER_ZERO_NUM >= 20190515
struct PACKET_CZ_REQ_AGIT_INVESTMENT {
	int16 packetType;
	int8 castle_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_AGIT_INVESTMENT, 0x0b2c);
#endif

#if PACKETVER_MAIN_NUM >= 20160601 || PACKETVER_RE_NUM >= 20160525 || defined(PACKETVER_ZERO)
struct PACKET_ZC_RANDOM_COMBINE_ITEM_UI_OPEN {
	int16 packetType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	int32 itemId;
#else
	int16 itemId;
#endif
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_RANDOM_COMBINE_ITEM_UI_OPEN, 0x0a4e);
#endif // PACKETVER_MAIN_NUM >= 20160601 || PACKETVER_RE_NUM >= 20160525 || defined(PACKETVER_ZERO)

#if PACKETVER_MAIN_NUM >= 20160504 || PACKETVER_RE_NUM >= 20160504 || defined(PACKETVER_ZERO)
struct PACKET_CZ_RANDOM_COMBINE_ITEM_UI_CLOSE {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_RANDOM_COMBINE_ITEM_UI_CLOSE, 0x0a70);
#endif // PACKETVER_MAIN_NUM >= 20160504 || PACKETVER_RE_NUM >= 20160504 || defined(PACKETVER_ZERO)

#if PACKETVER >= 20160302
struct PACKET_CZ_REQ_RANDOM_COMBINE_ITEM_sub {
	int16 index;
	int16 count;
} __attribute__((packed));

struct PACKET_CZ_REQ_RANDOM_COMBINE_ITEM {
	int16 packetType;
	int16 packetLength;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	int32 itemId;
#else
	int16 itemId;
#endif
	struct PACKET_CZ_REQ_RANDOM_COMBINE_ITEM_sub items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_RANDOM_COMBINE_ITEM, 0x0a4f);
#endif // PACKETVER >= 20160302

#if PACKETVER_MAIN_NUM >= 20160601 || PACKETVER_RE_NUM >= 20160525 || defined(PACKETVER_ZERO)
struct PACKET_ZC_ACK_RANDOM_COMBINE_ITEM {
	int16 packetType;
	int16 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_RANDOM_COMBINE_ITEM, 0x0a50);
#endif // PACKETVER_MAIN_NUM >= 20160601 || PACKETVER_RE_NUM >= 20160525 || defined(PACKETVER_ZERO)

#if PACKETVER_MAIN_NUM >= 20190703 || PACKETVER_RE_NUM >= 20190703 || PACKETVER_ZERO_NUM >= 20190709
struct PACKET_CZ_UNINSTALLATION {
	int16 PacketType;
	uint8 InstallationKind;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_UNINSTALLATION, 0x0b35);
#endif

// in 3 clients from same version
#if PACKETVER >= 20191127
struct PACKET_ZC_NOTIFY_EFFECT3 {
	int16 packetType;
	uint32 aid;
	uint32 effectId;
	uint64 num;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_EFFECT3, 0x0b69);
#elif PACKETVER_MAIN_NUM >= 20060911 || PACKETVER_AD_NUM >= 20060911 || PACKETVER_SAK_NUM >= 20060911 || defined(PACKETVER_RE) || defined(PACKETVER_ZERO)
struct PACKET_ZC_NOTIFY_EFFECT3 {
	int16 packetType;
	uint32 aid;
	uint32 effectId;
	uint32 num;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_EFFECT3, 0x0284);
#endif

#if PACKETVER >= 20100824
struct PACKET_CZ_SE_CASHSHOP_OPEN1 {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_SE_CASHSHOP_OPEN1, 0x0844);
#endif

#if PACKETVER >= 20191224
struct PACKET_CZ_SE_CASHSHOP_OPEN2 {
	int16 packetType;
	uint32 tab;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_SE_CASHSHOP_OPEN2, 0x0b6d);
#endif

#if PACKETVER >= 20190724
struct PACKET_CZ_GET_ACCOUNT_LIMTIED_SALE_LIST {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_GET_ACCOUNT_LIMTIED_SALE_LIST, 0x0b4c);
#endif

#if PACKETVER_MAIN_NUM >= 20200129 || PACKETVER_RE_NUM >= 20200205 || PACKETVER_ZERO_NUM >= 20191224
struct PACKET_ZC_SE_CASHSHOP_OPEN {
	int16 packetType;
	uint32 cashPoints;
	uint32 kafraPoints;
	uint32 tab;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SE_CASHSHOP_OPEN, 0x0b6e);
#elif PACKETVER >= 20140730
struct PACKET_ZC_SE_CASHSHOP_OPEN {
	int16 packetType;
	uint32 cashPoints;
	uint32 kafraPoints;
	uint32 tab;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SE_CASHSHOP_OPEN, 0x0a2b);
#elif PACKETVER_MAIN_NUM >= 20101123 || PACKETVER_RE_NUM >= 20120328 || defined(PACKETVER_ZERO)
struct PACKET_ZC_SE_CASHSHOP_OPEN {
	int16 packetType;
	uint32 cashPoints;
	uint32 kafraPoints;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SE_CASHSHOP_OPEN, 0x0845);
#endif

#if PACKETVER_MAIN_NUM >= 20190904 || PACKETVER_RE_NUM >= 20190904 || PACKETVER_ZERO_NUM >= 20190828
struct PACKET_CZ_NPC_EXPANDED_BARTER_MARKET_CLOSE {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_NPC_EXPANDED_BARTER_MARKET_CLOSE, 0x0b58);
#endif

#if PACKETVER_MAIN_NUM >= 20190904 || PACKETVER_RE_NUM >= 20190904 || PACKETVER_ZERO_NUM >= 20190828
struct PACKET_CZ_NPC_EXPANDED_BARTER_MARKET_PURCHASE_sub {
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint32 shopIndex;
	uint32 amount;
} __attribute__((packed));

struct PACKET_CZ_NPC_EXPANDED_BARTER_MARKET_PURCHASE {
	int16 packetType;
	int16 packetLength;
	struct PACKET_CZ_NPC_EXPANDED_BARTER_MARKET_PURCHASE_sub list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_NPC_EXPANDED_BARTER_MARKET_PURCHASE, 0x0b57);
#endif

#if PACKETVER >= 7
struct PACKET_ZC_STATE_CHANGE {
	int16 packetType;
	uint32 AID;
	int16 bodyState;
	int16 healthState;
	int32 effectState;
	int8 isPKModeON;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_STATE_CHANGE, 0x0229);
#else
struct PACKET_ZC_STATE_CHANGE {
	int16 PacketType;
	uint32 AID;
	int16 bodyState;
	int16 healthState;
	int16 effectState;
	int8 isPKModeON;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_STATE_CHANGE, 0x0119);
#endif

struct PACKET_ZC_AUTORUN_SKILL {
	int16 packetType;
	uint16 skill_id;
	uint32 skill_type;
	uint16 skill_lv;
	uint16 skill_sp;
	uint16 skill_range;
	char skill_name[NAME_LENGTH];
	char up_flag;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_AUTORUN_SKILL, 0x0147);

#if PACKETVER_MAIN_NUM >= 20170726 || PACKETVER_RE_NUM >= 20170621 || defined(PACKETVER_ZERO)
struct PACKET_ZC_RANDOM_UPGRADE_ITEM_UI_OPEN {
	int16 packetType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_RANDOM_UPGRADE_ITEM_UI_OPEN, 0x0ab4);

struct PACKET_ZC_ACK_RANDOM_UPGRADE_ITEM {
	int16 packetType;
	uint16 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_RANDOM_UPGRADE_ITEM, 0x0ab7);
#endif  // PACKETVER_MAIN_NUM >= 20170726 || PACKETVER_RE_NUM >= 20170621 || defined(PACKETVER_ZERO)

#if PACKETVER_MAIN_NUM >= 20170111 || PACKETVER_RE_NUM >= 20170111 || defined(PACKETVER_ZERO)
struct PACKET_CZ_RANDOM_UPGRADE_ITEM_UI_CLOSE {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_RANDOM_UPGRADE_ITEM_UI_CLOSE, 0x0ab5);

struct PACKET_CZ_REQ_RANDOM_UPGRADE_ITEM {
	int16 packetType;
#if PACKETVER_MAIN_NUM >= 20181121 || PACKETVER_RE_NUM >= 20180704 || PACKETVER_ZERO_NUM >= 20181114
	uint32 itemId;
#else
	uint16 itemId;
#endif
	uint16 index;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_RANDOM_UPGRADE_ITEM, 0x0ab6);
#endif  // PACKETVER_MAIN_NUM >= 20170111 || PACKETVER_RE_NUM >= 20170111 || defined(PACKETVER_ZERO)

#if PACKETVER_MAIN_NUM >= 20120503 || PACKETVER_RE_NUM >= 20120502 || defined(PACKETVER_ZERO)
struct PACKET_ZC_PERSONAL_INFOMATION_SUB {
	int8 type;
	int32 exp;
	int32 death;
	int32 drop;
} __attribute__((packed));
struct PACKET_ZC_PERSONAL_INFOMATION {
	int16 packetType;
	int16 length;
	int32 total_exp;
	int32 total_death;
	int32 total_drop;
	struct PACKET_ZC_PERSONAL_INFOMATION_SUB details[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PERSONAL_INFOMATION, 0x097b);
#elif PACKETVER_MAIN_NUM >= 20110627 || PACKETVER_RE_NUM >= 20110628
struct PACKET_ZC_PERSONAL_INFOMATION_SUB {
	int8 type;
	int16 exp;
	int16 death;
	int16 drop;
} __attribute__((packed));
struct PACKET_ZC_PERSONAL_INFOMATION {
	int16 packetType;
	int16 length;
	int16 total_exp;
	int16 total_death;
	int16 total_drop;
	struct PACKET_ZC_PERSONAL_INFOMATION_SUB details[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PERSONAL_INFOMATION, 0x08cb);
#endif // PACKETVER_MAIN_NUM >= 20110627 || PACKETVER_RE_NUM >= 20110628

struct PACKET_CZ_REQUEST_ACTNPC {
	int16 packetType;
	uint32 GID;
	uint32 targetGID;
	int8 action;
} __attribute__((packed));

#if PACKETVER < 3
struct PACKET_ZC_NOTIFY_SKILL {
	int16 PacketType;
	uint16 SKID;
	uint32 AID;
	uint32 targetID;
	uint32 startTime;
	int32 attackMT;
	int32 attackedMT;
	int16 damage;
	int16 level;
	int16 count;
	int8 action;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_SKILL, 0x0114);
#else
struct PACKET_ZC_NOTIFY_SKILL {
	int16 PacketType;
	uint16 SKID;
	uint32 AID;
	uint32 targetID;
	uint32 startTime;
	int32 attackMT;
	int32 attackedMT;
	int32 damage;
	int16 level;
	int16 count;
	int8 action;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_SKILL, 0x01de);
#endif

#if PACKETVER_MAIN_NUM >= 20130731 || PACKETVER_RE_NUM >= 20130724 || defined(PACKETVER_ZERO)
struct PACKET_ZC_USE_SKILL {
	int16 PacketType;
	uint16 SKID;
	int32 level;
	uint32 targetAID;
	uint32 srcAID;
	int8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_USE_SKILL, 0x09cb);
#else
struct PACKET_ZC_USE_SKILL {
	int16 PacketType;
	uint16 SKID;
	int16 level;
	uint32 targetAID;
	uint32 srcAID;
	int8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_USE_SKILL, 0x011a);
#endif

struct PACKET_ZC_NOTIFY_GROUNDSKILL {
	int16 PacketType;
	uint16 SKID;
	uint32 AID;
	int16 level;
	int16 xPos;
	int16 yPos;
	uint32 startTime;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_GROUNDSKILL, 0x0117);

#if PACKETVER_MAIN_NUM >= 20081112 || PACKETVER_RE_NUM >= 20081111 || defined(PACKETVER_ZERO)
struct PACKET_ZC_SKILL_POSTDELAY {
	int16 PacketType;
	uint16 SKID;
	uint32 DelayTM;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SKILL_POSTDELAY, 0x043d);
#endif

struct PACKET_ZC_NOTIFY_SKILL_POSITION {
	int16 PacketType;
	uint16 SKID;
	uint32 AID;
	uint32 targetID;
	uint32 startTime;
	int32 attackMT;
	int32 attackedMT;
	int16 xPos;
	int16 yPos;
	int16 damage;
	int16 level;
	int16 count;
	int8 action;
};

DEFINE_PACKET_HEADER(ZC_NOTIFY_SKILL_POSITION, 0x0115);

#if PACKETVER_MAIN_NUM >= 20130731 || PACKETVER_RE_NUM >= 20130707 || defined(PACKETVER_ZERO)
struct PACKET_ZC_C_MARKERINFO {
	int16 PacketType;
	uint32 AID;
	int16 xPos;
	int16 yPos;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_C_MARKERINFO, 0x09c1);
#endif

#if PACKETVER >= 20200902
struct GUILD_MEMBER_INFO {
	uint32 AID;
	uint32 GID;
	int16 head;
	int16 headPalette;
	int16 sex;
	int16 job;
	int16 level;
	int32 contributionExp;
	int32 currentState;
	int32 positionID;
	uint32 lastLoginTime;
	char char_name[NAME_LENGTH];
} __attribute__((packed));
struct PACKET_ZC_MEMBERMGR_INFO {
	int16 PacketType;
	int16 packetLength;
	struct GUILD_MEMBER_INFO guildMemberInfo[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MEMBERMGR_INFO, 0x0b7d);
#elif PACKETVER_MAIN_NUM >= 20161214 || PACKETVER_RE_NUM >= 20161130 || defined(PACKETVER_ZERO)
struct GUILD_MEMBER_INFO {
	uint32 AID;
	uint32 GID;
	int16 head;
	int16 headPalette;
	int16 sex;
	int16 job;
	int16 level;
	int32 contributionExp;
	int32 currentState;
	int32 positionID;
	uint32 lastLoginTime;
} __attribute__((packed));
struct PACKET_ZC_MEMBERMGR_INFO {
	int16 PacketType;
	int16 packetLength;
	struct GUILD_MEMBER_INFO guildMemberInfo[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MEMBERMGR_INFO, 0x0aa5);
#else  // false: PACKETVER_MAIN_NUM >= 20161214 || PACKETVER_RE_NUM >= 20161130 || defined(PACKETVER_ZERO)
struct GUILD_MEMBER_INFO {
	uint32 AID;
	uint32 GID;
	int16 head;
	int16 headPalette;
	int16 sex;
	int16 job;
	int16 level;
	int32 contributionExp;
	int32 currentState;
	int32 positionID;
	char intro[50];
	char char_name[NAME_LENGTH];
} __attribute__((packed));
struct PACKET_ZC_MEMBERMGR_INFO {
	int16 PacketType;
	int16 packetLength;
	struct GUILD_MEMBER_INFO guildMemberInfo[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MEMBERMGR_INFO, 0x0154);
#endif

#if PACKETVER >= 20200902
struct PACKET_ZC_GUILD_INFO {
	int16 PacketType;
	int GDID;
	int level;
	int userNum;
	int maxUserNum;
	int userAverageLevel;
	int exp;
	int maxExp;
	int point;
	int honor;
	int virtue;
	int emblemVersion;
	char guildname[NAME_LENGTH];
	char manageLand[MAP_NAME_LENGTH_EXT];
	int zeny;
	int masterGID;
	char masterName[NAME_LENGTH];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_GUILD_INFO, 0x0b7b);
#elif PACKETVER_MAIN_NUM >= 20161019 || PACKETVER_RE_NUM >= 20160921 || defined(PACKETVER_ZERO)
struct PACKET_ZC_GUILD_INFO {
	int16 PacketType;
	int GDID;
	int level;
	int userNum;
	int maxUserNum;
	int userAverageLevel;
	int exp;
	int maxExp;
	int point;
	int honor;
	int virtue;
	int emblemVersion;
	char guildname[NAME_LENGTH];
	char manageLand[MAP_NAME_LENGTH_EXT];
	int zeny;
	int masterGID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_GUILD_INFO, 0x0a84);
#else
struct PACKET_ZC_GUILD_INFO {
	int16 PacketType;
	int GDID;
	int level;
	int userNum;
	int maxUserNum;
	int userAverageLevel;
	int exp;
	int maxExp;
	int point;
	int honor;
	int virtue;
	int emblemVersion;
	char guildname[NAME_LENGTH];
	char masterName[NAME_LENGTH];
	char manageLand[MAP_NAME_LENGTH_EXT];
	int zeny;
} __attribute__((packed));
//0x150; [4144] this is packet for older versions?
DEFINE_PACKET_HEADER(ZC_GUILD_INFO, 0x01b6);
#endif

struct PACKET_ZC_POSITION_ID_NAME_INFO {
	int16 PacketType;
	int16 PacketLength;
	struct {
		int positionID;
		char posName[NAME_LENGTH];
	} posInfo[MAX_GUILDPOSITION];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_POSITION_ID_NAME_INFO, 0x0166);

struct PACKET_ZC_POSITION_INFO_sub {
	int positionID;
	int right;
	int ranking;
	int payRate;
} __attribute__((packed));

struct PACKET_ZC_POSITION_INFO {
	int16 PacketType;
	int16 PacketLength;
	struct PACKET_ZC_POSITION_INFO_sub posInfo[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_POSITION_INFO, 0x0160);

struct GUILD_SKILLDATA {
	uint16 id;
	int inf;
	uint16 level;
	uint16 sp;
	uint16 range2;
	char name[NAME_LENGTH];
	uint8 upFlag;
} __attribute__((packed));

struct PACKET_ZC_GUILD_SKILLINFO {
	int16 PacketType;
	int16 PacketLength;
	int16 skillPoint;
	struct GUILD_SKILLDATA skillInfo[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_GUILD_SKILLINFO, 0x0162);

struct RELATED_GUILD_INFO {
	int relation;
	int GDID;
	char guildname[NAME_LENGTH];
} __attribute__((packed));

struct PACKET_ZC_MYGUILD_BASIC_INFO {
	int16 PacketType;
	int16 PacketLength;
	struct RELATED_GUILD_INFO rgInfo[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MYGUILD_BASIC_INFO, 0x014c);

#if PACKETVER >= 20160316
struct PACKET_CZ_REQ_UPLOAD_MACRO_DETECTOR {
	int16 PacketType;
	char answer[16];
	uint16 imageSize;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_UPLOAD_MACRO_DETECTOR, 0x0a52);
#endif

#if PACKETVER >= 20160330
struct PACKET_ZC_ACK_UPLOAD_MACRO_DETECTOR {
	int16 PacketType;
	char captchaKey[4];
	int captchaFlag;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_UPLOAD_MACRO_DETECTOR, 0x0a53);
#endif

#if PACKETVER >= 20160316
struct PACKET_CZ_UPLOAD_MACRO_DETECTOR_CAPTCHA {
	int16 PacketType;
	int16 PacketLength;
	char captchaKey[4];
	char imageData[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_UPLOAD_MACRO_DETECTOR_CAPTCHA, 0x0a54);
#endif

#if PACKETVER >= 20160330
struct PACKET_ZC_COMPLETE_UPLOAD_MACRO_DETECTOR_CAPTCHA {
	int16 PacketType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_COMPLETE_UPLOAD_MACRO_DETECTOR_CAPTCHA, 0x0a55);
#endif

#if PACKETVER >= 20160316
struct PACKET_CZ_REQ_APPLY_MACRO_DETECTOR {
	int16 PacketType;
	uint32 AID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_APPLY_MACRO_DETECTOR, 0x0a56);
#endif

#if PACKETVER >= 20160330
struct PACKET_ZC_ACK_APPLY_MACRO_DETECTOR {
	int16 PacketType;
	int status;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_APPLY_MACRO_DETECTOR, 0x0a57);
#endif

#if PACKETVER >= 20160330
struct PACKET_ZC_APPLY_MACRO_DETECTOR {
	int16 PacketType;
	uint16 imageSize;
	char captchaKey[4];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_APPLY_MACRO_DETECTOR, 0x0a58);
#endif

#if PACKETVER >= 20160330
struct PACKET_ZC_APPLY_MACRO_DETECTOR_CAPTCHA {
	int16 PacketType;
	int16 PacketLength;
	char captchaKey[4];
	char imageData[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_APPLY_MACRO_DETECTOR_CAPTCHA, 0x0a59);
#endif

#if PACKETVER >= 20160316
struct PACKET_CZ_COMPLETE_APPLY_MACRO_DETECTOR_CAPTCHA {
	int16 PacketType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_COMPLETE_APPLY_MACRO_DETECTOR_CAPTCHA, 0x0a5a);
#endif

#if PACKETVER >= 20160330
struct PACKET_ZC_REQ_ANSWER_MACRO_DETECTOR {
	int16 PacketType;
	uint8 retryCount;
	int timeout;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_REQ_ANSWER_MACRO_DETECTOR, 0x0a5b);
#endif

#if PACKETVER >= 20160316
struct PACKET_CZ_ACK_ANSWER_MACRO_DETECTOR {
	int16 PacketType;
	char answer[16];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_ACK_ANSWER_MACRO_DETECTOR, 0x0a5c);
#endif

#if PACKETVER >= 20160330
struct PACKET_ZC_CLOSE_MACRO_DETECTOR {
	int16 PacketType;
	int status;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_CLOSE_MACRO_DETECTOR, 0x0a5d);
#endif

#if PACKETVER >= 20160323
struct PACKET_CZ_REQ_PREVIEW_MACRO_DETECTOR {
	int16 PacketType;
	int captchaID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_PREVIEW_MACRO_DETECTOR, 0x0a69);
#endif

#if PACKETVER >= 20160330
struct PACKET_ZC_ACK_PREVIEW_MACRO_DETECTOR {
	int16 PacketType;
	int captchaFlag;
	uint16 imageSize;
	char captchaKey[4];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_PREVIEW_MACRO_DETECTOR, 0x0a6a);
#endif

#if PACKETVER >= 20160330
struct PACKET_ZC_PREVIEW_MACRO_DETECTOR_CAPTCHA {
	int16 PacketType;
	int16 PacketLength;
	char captchaKey[4];
	char imageData[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PREVIEW_MACRO_DETECTOR_CAPTCHA, 0x0a6b);
#endif

#if PACKETVER >= 20160330
struct PACKET_CZ_REQ_PLAYER_AID_IN_RANGE {
	int16 PacketType;
	int16 xPos;
	int16 yPos;
	int8 RadiusRange;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_PLAYER_AID_IN_RANGE, 0x0a6c);
#endif

#if PACKETVER >= 20160330
struct PACKET_ZC_ACK_PLAYER_AID_IN_RANGE {
	int16 PacketType;
	int16 PacketLength;
	uint32 AID[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_PLAYER_AID_IN_RANGE, 0x0a6d);
#endif

struct PACKET_ZC_ACK_MAKE_GROUP {
	int16 PacketType;
	int8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_MAKE_GROUP, 0x00fa);

struct PACKET_ZC_PARTY_JOIN_REQ {
	int16 PacketType;
	int GRID;
	char groupName[NAME_LENGTH];
} __attribute__((packed));
#if PACKETVER < 20070821
DEFINE_PACKET_HEADER(ZC_PARTY_JOIN_REQ, 0x00fe);
#else
DEFINE_PACKET_HEADER(ZC_PARTY_JOIN_REQ, 0x02c6);
#endif

struct PACKET_ZC_PARTY_JOIN_REQ_ACK {
	int16 PacketType;
	char characterName[NAME_LENGTH];
	int result;
} __attribute__((packed));
#if PACKETVER < 20070821
DEFINE_PACKET_HEADER(ZC_PARTY_JOIN_REQ_ACK, 0x00fd);
#else
DEFINE_PACKET_HEADER(ZC_PARTY_JOIN_REQ_ACK, 0x02c5);
#endif

struct PACKET_ZC_NOTIFY_CHAT_PARTY {
	int16 PacketType;
	int16 PacketLength;
	int AID;
	char chatMsg[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_CHAT_PARTY, 0x0109);

struct PACKET_ZC_NOTIFY_POSITION_TO_GROUPM {
	int16 PacketType;
	int AID;
	int16 xPos;
	int16 yPos;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_POSITION_TO_GROUPM, 0x0107);

#if PACKETVER_ZERO_NUM >= 20210504
struct PACKET_ZC_NOTIFY_HP_TO_GROUPM {
	int16 PacketType;
	uint32 AID;
	int hp;
	int maxhp;
	int sp;
	int maxsp;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_HP_TO_GROUPM, 0x0bab);
#elif PACKETVER >= 20100119
struct PACKET_ZC_NOTIFY_HP_TO_GROUPM {
	int16 PacketType;
	uint32 AID;
	int hp;
	int maxhp;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_HP_TO_GROUPM, 0x080e);
#else  // PACKETVER >= 20100119
struct PACKET_ZC_NOTIFY_HP_TO_GROUPM {
	int16 PacketType;
	uint32 AID;
	int16 hp;
	int16 maxhp;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_HP_TO_GROUPM, 0x0106);
#endif  // PACKETVER >= 20100119

#if PACKETVER_MAIN_NUM >= 20170502 || PACKETVER_RE_NUM >= 20170419 || defined(PACKETVER_ZERO)
struct PACKET_ZC_NOTIFY_MEMBERINFO_TO_GROUPM {
	int16 PacketType;
	int AID;
	int16 job;
	int16 level;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_NOTIFY_MEMBERINFO_TO_GROUPM, 0x0abd);
#endif

struct PACKET_ZC_DELETE_MEMBER_FROM_GROUP {
	int16 PacketType;
	int AID;
	char characterName[NAME_LENGTH];
	int8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_DELETE_MEMBER_FROM_GROUP, 0x0105);

#if PACKETVER_MAIN_NUM >= 20230906
struct PACKET_CZ_REQ_TAKEOFF_EQUIP_ALL {
	int16 PacketType;
	uint32 location;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_TAKEOFF_EQUIP_ALL, 0x0bf5);
#elif PACKETVER_MAIN_NUM >= 20210818 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20210818
struct PACKET_CZ_REQ_TAKEOFF_EQUIP_ALL {
	int16 PacketType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_TAKEOFF_EQUIP_ALL, 0x0bad);
#endif  // PACKETVER_MAIN_NUM >= 20210818 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20210818

#if PACKETVER_MAIN_NUM >= 20210818 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_ACK_TAKEOFF_EQUIP_ALL {
	int16 PacketType;
	uint8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ACK_TAKEOFF_EQUIP_ALL, 0x0bae);
#endif  // PACKETVER_MAIN_NUM >= 20210818 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_ZERO_NUM >= 20210504
struct PACKET_ZC_BATTLEFIELD_NOTIFY_HP {
	int16 PacketType;
	uint32 AID;
	int hp;
	int maxhp;
	int sp;
	int maxsp;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_BATTLEFIELD_NOTIFY_HP, 0x0baa);
#elif PACKETVER >= 20140312
struct PACKET_ZC_BATTLEFIELD_NOTIFY_HP {
	int16 PacketType;
	uint32 AID;
	int hp;
	int maxhp;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_BATTLEFIELD_NOTIFY_HP, 0x0a0e);
#elif PACKETVER >= 20071009
struct PACKET_ZC_BATTLEFIELD_NOTIFY_HP {
	int16 PacketType;
	uint32 AID;
	char name[NAME_LENGTH];
	int16 hp;
	int16 maxhp;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_BATTLEFIELD_NOTIFY_HP, 0x02e0);
#endif  // PACKETVER >= 20071009

#if PACKETVER_ZERO_NUM >= 20210721
struct PACKET_ZC_QUEST_DIALOG {
	int16 PacketType;
	int16 PacketLength;
	uint32 NpcID;
	char message[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_QUEST_DIALOG, 0x0ba6);
#endif  // PACKETVER_ZERO_NUM >= 20210721

#if PACKETVER_ZERO_NUM >= 20210721
struct PACKET_ZC_MONOLOG_DIALOG {
	int16 PacketType;
	int16 PacketLength;
	uint32 NpcID;
	char message[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MONOLOG_DIALOG, 0x0ba9);
#endif  // PACKETVER_ZERO_NUM >= 20210721

#if PACKETVER_ZERO_NUM >= 20210721
struct PACKET_ZC_QUEST_DIALOG_MENU_LIST {
	int16 PacketType;
	int16 PacketLength;
	uint32 NpcID;
	char message[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_QUEST_DIALOG_MENU_LIST, 0x0ba7);
#endif  // PACKETVER_ZERO_NUM >= 20210721

#if PACKETVER_MAIN_NUM >= 20210317 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20210317
struct PACKET_CZ_CHOOSE_MENU_ZERO {
	int16 PacketType;
	uint32 NpcID;
	uint8 menuIndex;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_CHOOSE_MENU_ZERO, 0x0ba8);
#endif  // PACKETVER_MAIN_NUM >= 20210317 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20210317

#if PACKETVER_MAIN_NUM >= 20210203 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_DIALOG_TEXT_ALIGN {
	int16 PacketType;
	uint8 align;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_DIALOG_TEXT_ALIGN, 0x0ba1);
#endif  // PACKETVER_MAIN_NUM >= 20210203 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20191016 || PACKETVER_RE_NUM >= 20191016 || PACKETVER_ZERO_NUM >= 20191008
struct PACKET_CZ_GRADE_ENCHANT_SELECT_EQUIPMENT {
	int16 PacketType;
	int16 index;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_GRADE_ENCHANT_SELECT_EQUIPMENT, 0x0b59);
#endif

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct GRADE_ENCHANT_BLESSING {
	int32 id;
	int32 amount;
	int32 max_blessing;
	int32 bonus;
} __attribute__((packed));

struct GRADE_ENCHANT_MATERIAL {
	int32 nameid;
	int32 amount;
	int32 price;
	int32 downgrade;
	int8 breakable;
} __attribute__((packed));

struct PACKET_ZC_GRADE_ENCHANT_MATERIAL_LIST {
	int16 PacketType;
	int16 PacketLength;
	int16 index;
	int32 success_chance;
	struct GRADE_ENCHANT_BLESSING blessing_info;
	int32 protect_itemid; // used only for PACKETVER_RE_NUM >= 20200723 && PACKETVER_RE_NUM <= 20200819
	int32 protect_amount; // used only for PACKETVER_RE_NUM >= 20200723 && PACKETVER_RE_NUM <= 20200819
	struct GRADE_ENCHANT_MATERIAL material_info[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_GRADE_ENCHANT_MATERIAL_LIST, 0x0b5a);
#endif

#if PACKETVER_MAIN_NUM >= 20191016 || PACKETVER_RE_NUM >= 20191016 || PACKETVER_ZERO_NUM >= 20191008
struct PACKET_CZ_GRADE_ENCHANT_REQUEST {
	int16 PacketType;
	int16 index;
	int material_index;
	int8 blessing_flag;
	int blessing_amount;
	int8 protect_flag; // used only for PACKETVER_RE_NUM >= 20200723 && PACKETVER_RE_NUM <= 20200819
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_GRADE_ENCHANT_REQUEST, 0x0b5b);
#endif

#if PACKETVER_MAIN_NUM >= 20191016 || PACKETVER_RE_NUM >= 20191016 || PACKETVER_ZERO_NUM >= 20191008
struct PACKET_CZ_GRADE_ENCHANT_CLOSE_UI {
	int16 PacketType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_GRADE_ENCHANT_CLOSE_UI, 0x0b5c);
#endif

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_GRADE_ENCHANT_ACK {
	int16 PacketType;
	int16 index;
	int16 grade;
	int result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_GRADE_ENCHANT_ACK, 0x0b5d);
#endif

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_GRADE_ENCHANT_BROADCAST_RESULT {
	int16 packetType;
	char name[NAME_LENGTH];
	uint32 itemId;
	int16 grade;
	int8 status;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_GRADE_ENCHANT_BROADCAST_RESULT, 0x0b5e);
#endif

struct PACKET_ZC_SHOW_IMAGE {
	int16 packetType;
	char image[64];
	uint8 type;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SHOW_IMAGE, 0x01b3)

#if PACKETVER_MAIN_NUM >= 20131204 || PACKETVER_RE_NUM >= 20131120 || defined(PACKETVER_ZERO)
struct PACKET_ZC_WHISPER {
	int16 PacketType;
	int16 PacketLength;
	uint32 senderGID;
	char sender[NAME_LENGTH];
	uint8 isAdmin;
	char message[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_WHISPER, 0x09de)
// [4144] unconfirmed version
#elif PACKETVER >= 20091104
struct PACKET_ZC_WHISPER {
	int16 PacketType;
	int16 PacketLength;
	char sender[NAME_LENGTH];
	int32 isAdmin;
	char message[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_WHISPER, 0x0097)
#else  // PACKETVER_MAIN_NUM >= 20131204 || PACKETVER_RE_NUM >= 20131120 || defined(PACKETVER_ZERO)
struct PACKET_ZC_WHISPER {
	int16 PacketType;
	int16 PacketLength;
	char sender[NAME_LENGTH];
	char message[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_WHISPER, 0x0097)
#endif  // PACKETVER_MAIN_NUM >= 20131204 || PACKETVER_RE_NUM >= 20131120 || defined(PACKETVER_ZERO)

#if PACKETVER_MAIN_NUM >= 20220216 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_UPDATE_GDID {
	int16 PacketType;
	uint32 guildId;
	int emblemVersion;
	uint32 mode;
	uint8 isMaster;
	int32 interSid;
	char guildName[NAME_LENGTH];
	uint32 masterGID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_UPDATE_GDID, 0x02f7)
#else  // PACKETVER_MAIN_NUM >= 20220216 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_UPDATE_GDID {
	int16 PacketType;
	uint32 guildId;
	int emblemVersion;
	uint32 mode;
	uint8 isMaster;
	int32 interSid;
	char guildName[NAME_LENGTH];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_UPDATE_GDID, 0x016c)
#endif  // PACKETVER_MAIN_NUM >= 20220216 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20220216 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_CZ_APPROXIMATE_ACTOR {
	int16 PacketType;
	uint32 masterGID;
	uint16 unused1;
	uint8 unused2;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_APPROXIMATE_ACTOR, 0x0bb0)
#endif  // PACKETVER_MAIN_NUM >= 20220216 || PACKETVER_ZERO_NUM >= 20221024

struct PACKET_CZ_CONTACTNPC {
	int16 PacketType;
	uint32 AID;
	uint8 type;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_CONTACTNPC, 0x0090)

struct PACKET_ZC_ATTACK_FAILURE_FOR_DISTANCE {
	int16 PacketType;
	uint32 targetAID;
	int16 targetXPos;
	int16 targetYPos;
	int16 xPos;
	int16 yPos;
	int16 currentAttRange;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ATTACK_FAILURE_FOR_DISTANCE, 0x0139)

struct PACKET_ZC_START_CAPTURE {
	int16 PacketType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_START_CAPTURE, 0x019e)

struct PACKET_ZC_TRYCAPTURE_MONSTER {
	int16 PacketType;
	int8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_TRYCAPTURE_MONSTER, 0x01a0)

struct PACKET_ZC_PROPERTY_PET {
	int16 PacketType;
	char szName[NAME_LENGTH];
	int8 bModified;
	int16 nLevel;
	int16 nFullness;
	int16 nRelationship;
	int16 ITID;
#if PACKETVER >= 20081126
	int16 job;
#endif
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PROPERTY_PET, 0x01a2)

struct PACKET_ZC_CHANGESTATE_PET {
	int16 PacketType;
	int8 type;
	int GID;
	int data;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_CHANGESTATE_PET, 0x01a4)

struct PACKET_ZC_SPIRITS {
	int16 PacketType;
	uint32 AID;
	int16 num;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SPIRITS, 0x01d0)

struct PACKET_ZC_SPIRITS2 {
	int16 PacketType;
	uint32 AID;
	int16 num;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SPIRITS2, 0x01e1)

#if PACKETVER_MAIN_NUM >= 20200414 || PACKETVER_RE_NUM >= 20200723 || PACKETVER_ZERO_NUM >= 20200506
struct PACKET_ZC_SOULENERGY {
	int16 PacketType;
	uint32 AID;
	uint16 num;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SOULENERGY, 0x0b73)
#endif

struct PACKET_ZC_SAY_DIALOG {
	int16 PacketType;
	int16 PacketLength;
	uint32 NpcID;
	char message[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SAY_DIALOG, 0x00b4)

#if PACKETVER_MAIN_NUM >= 20220504
struct PACKET_ZC_SAY_DIALOG2 {
	int16 PacketType;
	int16 PacketLength;
	uint32 NpcID;
	uint8 type;
	char message[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SAY_DIALOG2, 0x0972)
#else  // PACKETVER_MAIN_NUM >= 20220504
struct PACKET_ZC_SAY_DIALOG2 {
	int16 PacketType;
	int16 PacketLength;
	uint32 NpcID;
	char message[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SAY_DIALOG2, 0x00b4)
#endif  // PACKETVER_MAIN_NUM >= 20220504

struct PACKET_ZC_WAIT_DIALOG {
	int16 PacketType;
	uint32 NpcID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_WAIT_DIALOG, 0x00b5)

#if PACKETVER_MAIN_NUM >= 20220504
struct PACKET_ZC_WAIT_DIALOG2 {
	int16 PacketType;
	uint32 NpcID;
	uint8 type;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_WAIT_DIALOG2, 0x0973)
#else  // PACKETVER_MAIN_NUM >= 20220504
struct PACKET_ZC_WAIT_DIALOG2 {
	int16 PacketType;
	uint32 NpcID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_WAIT_DIALOG2, 0x00b5)
#endif  // PACKETVER_MAIN_NUM >= 20220504

#if PACKETVER_MAIN_NUM >= 20220504
struct PACKET_ZC_DIALOG_WINDOW_SIZE {
	int16 PacketType;
	int height;
	int width;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_DIALOG_WINDOW_SIZE, 0x0ba2)
#endif  // PACKETVER_MAIN_NUM >= 20220504

#if PACKETVER_MAIN_NUM >= 20220504
struct PACKET_ZC_DIALOG_WINDOW_POS {
	int16 PacketType;
	int x;
	int y;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_DIALOG_WINDOW_POS, 0x0ba3)
#endif  // PACKETVER_MAIN_NUM >= 20220504

#if PACKETVER_MAIN_NUM >= 20220504
struct PACKET_ZC_DIALOG_WINDOW_POS2 {
	int16 PacketType;
	int x;
	int y;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_DIALOG_WINDOW_POS2, 0x0bb5)
#endif  // PACKETVER_MAIN_NUM >= 20220504

#if PACKETVER_MAIN_NUM >= 20220504
struct PACKET_ZC_PLAY_NPC_BGM {
	int16 PacketType;
	int16 PacketLength;
	uint8 playType;
	char bgm[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PLAY_NPC_BGM, 0x0b8c)
#elif PACKETVER >= 20091201
struct PACKET_ZC_PLAY_NPC_BGM {
	int16 PacketType;
	char bgm[NAME_LENGTH];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_PLAY_NPC_BGM, 0x07fe)
#endif  // PACKETVER >= 20091201

struct PACKET_CZ_MOVE_ITEM_FROM_BODY_TO_CART {
	int16 PacketType;
	int16 index;
	int count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOVE_ITEM_FROM_BODY_TO_CART, 0x0126)

struct PACKET_ZC_SOUND {
	int16 PacketType;
	char name[NAME_LENGTH];
	uint8 act;
	uint32 term;
	uint32 AID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SOUND, 0x01d3)

#if PACKETVER >= 20100420
struct PACKET_ZC_BUYING_STORE_ENTRY {
	int16 packetType;
	uint32 makerAID;
	char storeName[MESSAGE_SIZE];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_BUYING_STORE_ENTRY, 0x0814);
#endif

struct PACKET_ZC_STORE_ENTRY {
	int16 packetType;
	uint32 makerAID;
	char storeName[MESSAGE_SIZE];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_STORE_ENTRY, 0x0131);

struct CZ_PURCHASE_ITEM_FROMMC {
	int32 count; // [Stingor] int32 : une pile va jusqu'à MAX_AMOUNT
	int16 index;
} __attribute__((packed));

struct PACKET_CZ_PC_PURCHASE_ITEMLIST_FROMMC {
	int16 packetType;
	int16 packetLength;
	uint32 AID;
	struct CZ_PURCHASE_ITEM_FROMMC list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_PC_PURCHASE_ITEMLIST_FROMMC, 0x0134);

struct PACKET_CZ_PC_PURCHASE_ITEMLIST_FROMMC2 {
	int16 packetType;
	int16 packetLength;
	uint32 AID;
	uint32 UniqueID;
	struct CZ_PURCHASE_ITEM_FROMMC list[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_PC_PURCHASE_ITEMLIST_FROMMC2, 0x0801);

#if PACKETVER >= 20100309
struct PACKET_ZC_DISAPPEAR_BUYING_STORE_ENTRY {
	int16 packetType;
	uint32 makerAID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_DISAPPEAR_BUYING_STORE_ENTRY, 0x0816);
#endif

#if PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_OPEN_REFORM_UI {
	int16 PacketType;
	int32 ITID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_OPEN_REFORM_UI, 0x0b8f);
#endif  // PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_CZ_CLOSE_REFORM_UI {
	int16 PacketType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_CLOSE_REFORM_UI, 0x0b90);
#endif  // PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_CZ_ITEM_REFORM {
	int16 PacketType;
	int32 ITID;
	int16 index;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_ITEM_REFORM, 0x0b91);
#endif  // PACKETVER_MAIN_NUM >= 20200916 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_ITEM_REFORM_ACK {
	int16 PacketType;
	int16 index;
	int8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ITEM_REFORM_ACK, 0x0b92);
#endif  // PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20220216 || PACKETVER_ZERO_NUM >= 20220316
struct PACKET_CZ_USE_PACKAGEITEM {
	int16 PacketType;
	uint16 index;
	uint32 AID;
	uint32 itemID;
	uint32 BoxIndex;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_USE_PACKAGEITEM, 0x0baf)
#endif  // PACKETVER_MAIN_NUM >= 20220216 || PACKETVER_ZERO_NUM >= 20220316

#if PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_CZ_REQUEST_RANDOM_ENCHANT {
	int16 PacketType;
	int64 enchant_group;
	int16 index;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQUEST_RANDOM_ENCHANT, 0x0b9b);
#endif // PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_CZ_REQUEST_PERFECT_ENCHANT {
	int16 PacketType;
	int64 enchant_group;
	int16 index;
	uint32 ITID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQUEST_PERFECT_ENCHANT, 0x0b9c);
#endif // PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_CZ_REQUEST_UPGRADE_ENCHANT {
	int16 PacketType;
	int64 enchant_group;
	int16 index;
	int16 slot;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQUEST_UPGRADE_ENCHANT, 0x0b9d);
#endif // PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_CZ_REQUEST_RESET_ENCHANT {
	int16 PacketType;
	int64 enchant_group;
	int16 index;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQUEST_RESET_ENCHANT, 0x0b9e);
#endif // PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20210203 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_ZC_RESPONSE_ENCHANT {
	int16 PacketType;
	int32 msgId;
	uint32 ITID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_RESPONSE_ENCHANT, 0x0b9f);
#endif // PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024
struct PACKET_CZ_CLOSE_UI_ENCHANT {
	int16 PacketType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_CLOSE_UI_ENCHANT, 0x0ba0);
#endif // PACKETVER_MAIN_NUM >= 20201118 || PACKETVER_RE_NUM >= 20211103 || PACKETVER_ZERO_NUM >= 20221024

#if PACKETVER_MAIN_NUM >= 20221005
struct PACKET_ZC_SPECIALPOPUP {
	int16 PacketType;
	int32 ppId;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_SPECIALPOPUP, 0x0bbe);
#endif  // PACKETVER_MAIN_NUM >= 20221005

#if PACKETVER >= 20140611
struct PACKET_ZC_GOLDPCCAFE_POINT {
	// Note: 2014-04-30 has 1 byte less, but those packets are only functional after 2014-06-11Ragexe
	uint16 PacketType;
	int8 isActive; //< 1 = yes, 0 = no
	int8 mode;
	int32 point;
	int32 playedTime;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_GOLDPCCAFE_POINT , 0x0a15);
#endif // PACKETVER >= 20140611

#if PACKETVER >= 20140430
struct PACKET_CZ_DYNAMICNPC_CREATE_REQUEST {
	uint16 PacketType;
	char name[NAME_LENGTH];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_DYNAMICNPC_CREATE_REQUEST, 0x0a16);
#endif // PACKETVER >= 20140430

#if PACKETVER_MAIN_NUM >= 20140430 || PACKETVER_RE_NUM >= 20140430 || defined(PACKETVER_ZERO)
struct PACKET_ZC_DYNAMICNPC_CREATE_RESULT {
	uint16 PacketType;
	uint32 result; // enum dynamicnpc_create_result
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_DYNAMICNPC_CREATE_RESULT , 0x0a17);
#endif // PACKETVER_MAIN_NUM >= 20140430 || PACKETVER_RE_NUM >= 20140430 || defined(PACKETVER_ZERO)

struct PACKET_CZ_REQ_GUILD_EMBLEM_IMG1 {
	int16 packetType;
	int32 guild_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_GUILD_EMBLEM_IMG1, 0x0151);

#if PACKETVER >= 20190724
struct PACKET_CZ_REQ_GUILD_EMBLEM_IMG3 {
	int16 packetType;
	int32 guild_id;
	int32 emblem_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_GUILD_EMBLEM_IMG3, 0x0b46);
#endif  // PACKETVER >= 20190724

#if PACKETVER_MAIN_NUM >= 20190619 || PACKETVER_RE_NUM >= 20190605 || PACKETVER_ZERO_NUM >= 20190626
struct PACKET_CZ_REQ_GUILD_EMBLEM_IMG2 {
	int16 packetType;
	int32 guild_id;
	int32 emblem_id;
	int32 unused;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_GUILD_EMBLEM_IMG2, 0x0b1e);
#elif PACKETVER_MAIN_NUM >= 20190227 || PACKETVER_RE_NUM >= 20190227 || PACKETVER_ZERO_NUM >= 20190313
struct PACKET_CZ_REQ_GUILD_EMBLEM_IMG2 {
	int16 packetType;
	int32 guild_id;
	int32 emblem_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_REQ_GUILD_EMBLEM_IMG2, 0x0b1e);
#endif  // PACKETVER_MAIN_NUM >= 20190619 || PACKETVER_RE_NUM >= 20190605 || PACKETVER_ZERO_NUM >= 20190626

#if PACKETVER_MAIN_NUM >= 20190807 || PACKETVER_RE_NUM >= 20190731 || PACKETVER_ZERO_NUM >= 20190814
struct PACKET_ZC_CHANGE_GUILD {
	int16 packetType;
	int32 guild_id;
	uint32 emblem_id;
	uint32 AID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_CHANGE_GUILD, 0x0b47);
// 20190619 main exists in first versions, then removed
// 20190605 re first versions with other packet size
#elif PACKETVER_MAIN_NUM >= 20190703 || PACKETVER_RE_NUM >= 20190605 || PACKETVER_ZERO_NUM >= 20190709
struct PACKET_ZC_CHANGE_GUILD {
	int16 packetType;
	int32 guild_id;
	uint32 emblem_id;
	uint32 AID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_CHANGE_GUILD, 0x0b1f);
#else  // PACKETVER_MAIN_NUM >= 20190807 || PACKETVER_RE_NUM >= 20190731 || PACKETVER_ZERO_NUM >= 20190814
struct PACKET_ZC_CHANGE_GUILD {
	int16 packetType;
	uint32 AID;
	int32 guild_id;
	uint16 emblem_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_CHANGE_GUILD, 0x01b4);
#endif  // PACKETVER_MAIN_NUM >= 20190807 || PACKETVER_RE_NUM >= 20190731 || PACKETVER_ZERO_NUM >= 20190814

#if PACKETVER_MAIN_NUM >= 20190821 || PACKETVER_RE_NUM >= 20190807 || PACKETVER_ZERO_NUM >= 20190710
enum ZC_GUILD_EMBLEM_TYPE {
	ZC_GUILD_EMBLEM_TYPE_CLEAR = 0,
	ZC_GUILD_EMBLEM_TYPE_ADD = 1,
	ZC_GUILD_EMBLEM_TYPE_COMPLETE = 2,
};

struct PACKET_ZC_GUILD_EMBLEM_IMG {
	int16 packetType;
	int16 packetLength;
	uint16 result;
	int32 guild_id;
	uint32 emblem_id;
	char emblem_data[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_GUILD_EMBLEM_IMG, 0x0b36);
#else  // PACKETVER_MAIN_NUM >= 20190821 || PACKETVER_RE_NUM >= 20190807 || PACKETVER_ZERO_NUM >= 20190710
struct PACKET_ZC_GUILD_EMBLEM_IMG {
	int16 packetType;
	int16 packetLength;
	int32 guild_id;
	uint32 emblem_id;
	char emblem_data[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_GUILD_EMBLEM_IMG, 0x0152);
#endif  // PACKETVER_MAIN_NUM >= 20190821 || PACKETVER_RE_NUM >= 20190807 || PACKETVER_ZERO_NUM >= 20190710

#if PACKETVER_MAIN_NUM >= 20171213 || PACKETVER_RE_NUM >= 20171213 || PACKETVER_ZERO_NUM >= 20171214
struct PACKET_CZ_ADVENTURER_AGENCY_JOIN_REQ {
	int16 packetType;
	int GID;
	int AID;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_ADVENTURER_AGENCY_JOIN_REQ, 0x0ae6);
#endif  // PACKETVER_MAIN_NUM >= 20171213 || PACKETVER_RE_NUM >= 20171213 || PACKETVER_ZERO_NUM >= 20171214

#if PACKETVER_MAIN_NUM >= 20191218 || PACKETVER_RE_NUM >= 20191211 || PACKETVER_ZERO_NUM >= 20191224
struct PACKET_ZC_ADVENTURER_AGENCY_JOIN_RESULT {
	int16 packetType;
	char player_name[NAME_LENGTH];
	char party_name[NAME_LENGTH];
	int AID;
	int result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ADVENTURER_AGENCY_JOIN_RESULT, 0x0afa);
#endif  // PACKETVER_MAIN_NUM >= 20191218 || PACKETVER_RE_NUM >= 20191211 || PACKETVER_ZERO_NUM >= 20191224

#if PACKETVER_MAIN_NUM >= 20191218 || PACKETVER_RE_NUM >= 20191211 || PACKETVER_ZERO_NUM >= 20191224
struct PACKET_ZC_ADVENTURER_AGENCY_JOIN_REQ {
	int16 packetType;
	int GRID;
	int AID;
	char groupName[NAME_LENGTH];
	int16 level;
	int16 job;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_ADVENTURER_AGENCY_JOIN_REQ, 0x0ae7);
#endif  // PACKETVER_MAIN_NUM >= 20191218 || PACKETVER_RE_NUM >= 20191211 || PACKETVER_ZERO_NUM >= 20191224

#if PACKETVER_MAIN_NUM >= 20191218 || PACKETVER_RE_NUM >= 20191211 || PACKETVER_ZERO_NUM >= 20191224
struct PACKET_CZ_ADVENTURER_AGENCY_JOIN_RESULT {
	int16 packetType;
	int GRID;
	int AID;
	int8 result;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_ADVENTURER_AGENCY_JOIN_RESULT, 0x0af8);
#endif  // PACKETVER_MAIN_NUM >= 20191218 || PACKETVER_RE_NUM >= 20191211 || PACKETVER_ZERO_NUM >= 20191224

// [Stingor] Client <-> server custom packets.
// ZONE 0x0F00..0x0FFF : au-dessus de l'opcode max du client (0x0C35) => vus par le
// client comme flag=-1 (variable, inconnu), immunisés contre les montées de version
// du client ET contre les collisions de longueur fixe. Côté serveur, MAX_PACKET_DB a
// été remonté à 0xFFF (clif.hpp) pour permettre l'enregistrement des CZ.
// La table de ce fichier fait foi : moonclient en relève les opcodes (tools/packetgen).
//
// ZC (server -> client): sends the player's char_id + all settings on login.
// Variable-length.
// Layout: [packetType:2][packetLength:2][char_id:4][count:2][{id:2, value:2} * count]
struct PACKET_ZC_MOONLIGHT_SETTINGS {
	int16 packetType;
	int16 packetLength;
	uint32 char_id;
	int16 count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_SETTINGS, 0x0f05);  // ex-0x0bfe

// CZ (client -> server): reports a single setting change. Fixed 10 bytes.
// Layout: [packetType:2][packetLength:2][id:2][value:4]
struct PACKET_CZ_MOONLIGHT_SETTING {
	int16 packetType;
	int16 packetLength;
	int16 id;
	uint32 value;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_SETTING, 0x0f04);  // ex-0x0bfd

// CZ (client -> server): poignée de main de l'ancien client à DLL. Elle n'a plus
// de gestionnaire : le serveur n'en connaît que la longueur (clif_packetdb.hpp),
// lit le paquet et l'ignore. Le numéro reste réservé.
// Layout: [packetType:2][packetLength:2][sha256:32][machine_guid:36][patch_index:4]
struct PACKET_CZ_MOONLIGHT_INTEGRITY {
	int16 packetType;
	int16 packetLength;
	uint8 hash[32];
	char  machine_guid[36];  // registry MachineGuid, NOT null-terminated
	int32 patch_index;       // -1 = never patched
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_INTEGRITY, 0x0f02);  // ex-0x0bfb

// CZ (client -> serveur) : la poignée de main de moonclient. Son patcheur intégré
// tient le contenu à jour ; elle dit la machine et le dernier patch de sa chaîne.
// Layout : [packetType:2][packetLength:2][machine_guid:36][patch_index:4]
//          [commit:16][tree_modified:1]
// Longueur variable, pour qu'un champ ajouté plus tard ne casse pas le découpage.
// Un moonclient antérieur à la révision s'arrête à `patch_index` : le serveur
// l'accepte encore, sans révision.
struct PACKET_CZ_MOONCLIENT_INTEGRITY {
	int16 packetType;
	int16 packetLength;
	char  machine_guid[36];  // MachineGuid du registre, SANS zéro terminal
	int32 patch_index;       // last_patch_index de moonclient-patch.dat ; -1 = jamais patché
	char  commit[16];        // révision git abrégée du binaire, complétée de zéros
	uint8 tree_modified;     // 1 : bâti sur un arbre portant des retouches non validées
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONCLIENT_INTEGRITY, 0x0f39);

// ZC (server -> client): tells the client it is outdated
// before the server kicks it. The client shows a popup then the kick fires
// ~5 seconds later. Fixed 4 bytes. Layout: [packetType:2][packetLength:2]
struct PACKET_ZC_MOONLIGHT_KICK_NOTICE {
	int16 packetType;
	int16 packetLength;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_KICK_NOTICE, 0x0f03);  // ex-0x0bfa

// ZC (server -> client): relays a Discord chat message to the client.
// Variable-length. Layout: [packetType:2][packetLength:2][msg:variable, null-terminated]
// Sent only to players whose relay setting is ON (moonclient keeps it ON and filters by chat tab).
struct PACKET_ZC_MOONLIGHT_DISCORD_MSG {
	int16 packetType;
	int16 packetLength;
	char msg[1];  // variable-length, null-terminated; pre-formatted as "[#gonryun][author] text" by tools/moonbot_service.py
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_DISCORD_MSG, 0x0f08);  // ex-0x0c1f

// CZ (client -> server): preset management command. Variable-length.
// Layout: [type:2][len:2][cmd:1][no:1][name:variable, may be empty, not null-terminated]
// cmd: 1=LIST, 2=SAVE(no,name), 3=LOAD(no), 4=DELETE(no), 5=SET_AUTOLOAD(no, 0=disable all),
//      6=RENAME(no,name), 7=CREATE(name; no ignored)
struct PACKET_CZ_MOONLIGHT_PRESET_CMD {
	int16 packetType;
	int16 packetLength;
	uint8 cmd;
	uint8 no;
	char  name[1];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_PRESET_CMD, 0x0f06);  // ex-0x0c20

// ZC (server -> client): sends the preset list. Variable-length.
// Layout: [type:2][len:2][active_no:1][count:1]
// Followed by count entries: [no:1][autoload:1][namelen:1][name:namelen bytes, not null-terminated]
struct PACKET_ZC_MOONLIGHT_PRESET_LIST {
	int16 packetType;
	int16 packetLength;
	uint8 active_no;
	uint8 count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_PRESET_LIST, 0x0f07);  // ex-0x0c21

// ZC (server -> client): private damage notification for DPS meter.
// Sent SELF-only when a skill unit (Storm Gust, Meteor Storm, LoV…) deals
// damage, so the client can attribute the hit to the original caster's AID
// without changing the visual ZC_NOTIFY_SKILL packet.
// Layout: [type:2][len:2][src_aid:4][damage:4]  — 12 bytes total.
// Depuis le passage à 0x0F09 (au-dessus de 0x0C35), l'opcode est flag=-1 côté
// client = VARIABLE (longueur lue du flux). L'ancienne contrainte "doit rester
// 12 octets" (0x0C22 était fixe-12 dans le client, ce qui gelait le jeu si on
// ajoutait un champ) NE S'APPLIQUE PLUS : ce paquet peut désormais être étendu
// (ex. ajouter skill_id) sans désync, tant que packetLength est correct.
struct PACKET_ZC_MOONLIGHT_SKILL_DMG {
	int16  packetType;
	int16  packetLength;
	uint32 src_aid;
	int32  damage;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_SKILL_DMG, 0x0f09);  // ex-0x0c22

// CZ (client -> server): cheat detection report. Fixed 100 bytes.
// Layout: [packetType:2][packetLength:2][tool_name:32][detail:64]
// Sent once per new detection; only accepted from client_verified sessions.
struct PACKET_CZ_MOONLIGHT_CHEAT_REPORT {
	int16 packetType;
	int16 packetLength;
	char tool_name[32];
	char detail[64];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_CHEAT_REPORT, 0x0f0a);  // ex-0x0c23

// CZ (client -> server): request technical data for an item or a skill. Fixed 10.
// Layout: [packetType:2][packetLength:2][id:4][is_skill:1][scope:1]
//   scope (item only): 0 = normal drops, 1 = MVP rewards (two separate on-demand
//   buttons client-side, so the expensive mvpitem scan runs only when asked).
struct PACKET_CZ_MOONLIGHT_REQ_TECHDATA {
	int16  packetType;
	int16  packetLength;
	uint32 id;
	uint8  is_skill;
	uint8  scope;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_REQ_TECHDATA, 0x0f0b);

// ZC (server -> client): technical-data response for the enriched description.
// Variable-length. Header: [packetType:2][packetLength:2][id:4][is_skill:1][scope:1] then:
//   is_skill=0 (item drops) : [count:1][truncated:1][treasure_excluded:1] then `count` entries:
//     [mob_id:4][rate:4 (1/100 %, VIP+level-adjusted like @whodrops)]
//     [boss:1 (0 normal / 1 mini-boss / 2 MVP)]
//     [src:1 (0 = normal drop / 1 = MVP reward)][namelen:1][name:namelen]
//   is_skill=1 (skill cast)  : [max_lv:1] then `max_lv` entries:
//     [cast_var:4][cast_fixed:4][cooldown:4][after_delay:4]  (all ms)
// scope echoes the request so the client caches drops/MVP separately.
// The variable payload is appended manually with WFIFO; packetLength is set last.
struct PACKET_ZC_MOONLIGHT_TECHDATA {
	int16  packetType;
	int16  packetLength;
	uint32 id;
	uint8  is_skill;
	uint8  scope;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_TECHDATA, 0x0f0c);

// CZ (client -> server): estimate a skill's damage. Fixed 14.
// Layout: [packetType:2][packetLength:2][skill_id:4][skill_lv:2][target_mob_id:4]
//   skill_lv 0 = utiliser le niveau appris par le joueur (pc_checkskill).
//   target_mob_id 0 = dummy neutre 0-def (dégâts bruts) ; sinon = vrai monstre
//   (ses vrais def/mdef/élément/race/taille -> dégâts réels contre lui).
struct PACKET_CZ_MOONLIGHT_REQ_DAMAGE {
	int16  packetType;
	int16  packetLength;
	uint32 skill_id;
	uint16 skill_lv;
	uint32 target_mob_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_REQ_DAMAGE, 0x0f0d);

// ZC (server -> client): estimated skill damage. VARIABLE length : les champs
// fixes ci-dessous, PUIS [namelen:1][name] (nom du monstre, vide pour dummy/soi).
// target_mob_id renvoyé en écho (0 = neutre, 0xFFFFFFFF = soi-même, sinon mob).
// status: 0 = ok, 1 = sort non offensif, 2 = erreur. atk_type = BF_WEAPON/MAGIC/MISC.
struct PACKET_ZC_MOONLIGHT_DAMAGE {
	int16  packetType;
	int16  packetLength;
	uint32 skill_id;
	uint16 skill_lv;
	uint32 target_mob_id;
	uint8  status;
	uint8  atk_type;
	uint16 hits;      // div_ (nombre de coups)
	int64  dmg_min;
	int64  dmg_max;
	int64  dmg_avg;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_DAMAGE, 0x0f0e);

// ZC (server -> client): métadonnées item_db des items du storage. VARIABLE.
// Layout :
//   [packetType:2][packetLength:2][count:2]
//   puis count * [id:4][sell:4][subtype:1][equip:4][slots:2]   (15 octets)
//   puis [flags:1]                                              (e_moonlight_storage_prices_flag)
//   packetLength = 6 + count*15 + 1
// Une entrée par place occupée : le même id peut revenir, le client dédoublonne.
//
// Envoyé juste après clif_storagelist (perso/guilde/premium), et pour un seul
// objet quand un objet entre dans le storage ouvert.
//
// DÉCOUPAGE : packetLength reste sous INT16_MAX, soit au plus 2 183 entrées par
// trame. Au-delà, la liste part en plusieurs trames consécutives ; seule la
// première porte MOONLIGHT_STORAGE_PRICES_FIRST. Le client :
//   - FIRST présent : vide sa table, puis y ajoute les entrées ;
//   - FIRST absent  : ajoute les entrées à la table (suite d'une liste découpée,
//                     ou objet entré dans le storage ouvert).
// Une ouverture envoie toujours au moins une trame FIRST, vide si le storage l'est.
//
// COMPATIBILITÉ : [flags:1] vient APRÈS les entrées. Un lecteur antérieur qui lit
// count entrées et ignore la fin de trame (le viewer, qui fusionne
// toujours) lit ces trames sans changement.
enum e_moonlight_storage_prices_flag : uint8 {
	MOONLIGHT_STORAGE_PRICES_FIRST = 0x01, ///< première trame d'une liste neuve : repartir de zéro
};

struct PACKET_ZC_MOONLIGHT_STORAGE_PRICES {
	int16 packetType;
	int16 packetLength;
	int16 count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_STORAGE_PRICES, 0x0f0f);

// CZ (client -> server): sertissage rapide — demande la liste des cartes de
// l'inventaire compatibles avec un équipement donné (menu contextuel du viewer).
// index_equip = index d'inventaire CLIENT de l'équipement (server_index() côté serveur).
// Fixe 6.
struct PACKET_CZ_MOONLIGHT_REQ_COMPAT_CARDS {
	int16  packetType;
	int16  packetLength;
	uint16 index_equip;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_REQ_COMPAT_CARDS, 0x0f18);

// ZC (server -> client): réponse au sertissage rapide. VARIABLE.
// Layout: [packetType:2][packetLength:2][index_equip:2][count:2] puis
//   count * [index_card:2] (index d'inventaire CLIENT de chaque carte compatible).
// index_equip renvoyé en écho pour que le client valide qu'il s'agit bien de la
// requête en cours. La compatibilité est calculée par pc_can_insert_card (prédicat
// EXACT du sertissage) -> aucun faux positif : chaque carte listée sera acceptée.
struct PACKET_ZC_MOONLIGHT_COMPAT_CARDS {
	int16  packetType;
	int16  packetLength;
	uint16 index_equip;
	int16  count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_COMPAT_CARDS, 0x0f19);

// CZ (client -> server): "je viens de sauter" (barre espace). AUCUN payload — le
// serveur connaît l'émetteur par sa session. Fixe 4.
// Le saut est purement ESTHÉTIQUE : le client décale le sprite en hauteur, la
// position logique du personnage ne bouge pas (ni case, ni portée, ni collision).
// Le serveur ne fait donc que RELAYER, sous cooldown anti-flood (cf.
// clif_parse_moonlight_jump) — même traitement que les emotes, pour la même raison.
struct PACKET_CZ_MOONLIGHT_JUMP {
	int16 packetType;
	int16 packetLength;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_JUMP, 0x0f1a);

// ZC (server -> client) AREA SANS SELF: le joueur `gid` vient de sauter, joue
// l'animation sur son sprite. Fixe 8. Envoyé UNIQUEMENT aux sessions
// client_verified : un client vanilla qui reçoit un opcode > 0x0C35 vide son buffer
// de réception (RecvBuffer_ResetAll_OnUnknownOpcode) et perdrait les paquets
// suivants du même flush — desync réel, pas cosmétique.
// Sans self : le sauteur s'anime déjà localement au moment de l'appui.
struct PACKET_ZC_MOONLIGHT_JUMP {
	int16  packetType;
	int16  packetLength;
	uint32 gid;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_JUMP, 0x0f1b);

// ZC (server -> client) SELF: maîtrise culinaire (`COOK_MASTERY`, plage [0,1999]).
//
// Pourquoi un paquet pour UNE valeur : c'est le seul terme de la formule de réussite
// de la cuisine que le client ne peut pas connaître. Tous les autres lui sont
// accessibles (niveau de base, DEX, LUK, itemlv de la recette via le YAML de recettes,
// niveau du kit via l'objet consommé). Sans elle, l'estimation affichable est une
// fourchette de ~22 points de pourcentage — inutilisable :
//   make_per += 100 * (rnd()%(30 + 5*(cm/400) - lo) + lo),  lo = 6 + cm/80
// soit [600,2900] à maîtrise nulle et [3000,4900] à maîtrise pleine (skill.cpp,
// branche `default:` de skill_produce_mix, « Assume Cooking Dish »).
//
// Et elle vaut d'être montrée pour elle-même : la maîtrise monte à chaque plat réussi
// et REDESCEND à chaque échec (skill.cpp, pc_setparam SP_COOKMASTERY), sans que le jeu
// ne l'affiche NULLE PART. Un joueur ne peut aujourd'hui ni la connaître ni la suivre.
//
// Poussée au login vérifié (clif_moonclient_grant_verified) et à chaque changement de
// valeur (pc_setparam). Fixe 6.
struct PACKET_ZC_MOONLIGHT_COOK_MASTERY {
	int16 packetType;
	int16 packetLength;
	int16 mastery;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_COOK_MASTERY, 0x0f1c);

// ── Partitions du coffre de compte (lot 5 bis, docs/plan-storage-etendu.md) ──
//
// Le coffre unique se range en partitions, comme un disque : une MARQUE par
// case (0 = non classé, 1..MAX_STORAGE_PARTITION), gardée par le serveur, qui ne
// déplace aucun objet. Les définitions (nom, icône, taille, rang) sont au
// serveur, table `storage_partition` (lot 5 ter, ZC 0x0F75 / CZ 0x0F76).
// 🔴 SESSIONS VÉRIFIÉES SEULEMENT, et le client n'envoie rien avant d'avoir lu
// MOONCLIENT_RULE_STORAGE_PARTITION_MAX.

// CZ (client -> server): la partition affichée, où iront les dépôts. Fixe 5.
// Layout: [packetType:2][packetLength:2][partition:1]
struct PACKET_CZ_MOONLIGHT_STORAGE_PARTITION_SELECT {
	int16 packetType;
	int16 packetLength;
	uint8 partition;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_STORAGE_PARTITION_SELECT, 0x0f72);

// CZ (client -> server): ranger une case du coffre OUVERT dans une partition.
// Fixe 7. Layout: [packetType:2][packetLength:2][index:2][partition:1]
//   index : numéro de case du client (celui des listes du coffre).
struct PACKET_CZ_MOONLIGHT_STORAGE_PARTITION_MOVE {
	int16 packetType;
	int16 packetLength;
	uint16 index;
	uint8 partition;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_STORAGE_PARTITION_MOVE, 0x0f73);

// ZC (server -> client): la partition affichée et les marques. VARIABLE.
// Layout: [packetType:2][packetLength:2][active:1][flags:1][count:2]
//         puis count * [index:2][partition:1]
//   index : numéro de case du client.
//   flags & MOONLIGHT_STORAGE_PARTITIONS_FIRST : liste neuve, juste après la
//     liste du coffre. Le client remet TOUTES ses cases à 0, puis applique les
//     entrées (seules les cases classées y figurent). Découpée sous INT16_MAX :
//     seule la première trame porte FIRST.
//   Sans FIRST : seules les cases citées changent (dépôt, rangement) ; count = 0
//     confirme seulement `active`.
enum e_moonlight_storage_partitions_flag : uint8 {
	MOONLIGHT_STORAGE_PARTITIONS_FIRST = 0x01,
};

struct PACKET_ZC_MOONLIGHT_STORAGE_PARTITIONS {
	int16 packetType;
	int16 packetLength;
	uint8 active;
	uint8 flags;
	uint16 count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_STORAGE_PARTITIONS, 0x0f74);

// ── Gestionnaire de partitions (lot 5 ter) ──────────────────────────────────
//
// Le joueur crée, supprime, redimensionne, renomme, décore et ordonne ses
// partitions. Le raw (0) n'a pas de définition : sa capacité est `Max` moins la
// somme des tailles. 🔴 SESSIONS VÉRIFIÉES SEULEMENT.

// ZC (server -> client): les définitions et le verdict de la dernière
// opération. VARIABLE.
// Layout: [packetType:2][packetLength:2][result:1][count:1]
//         puis count * [id:1][order:1][size:2][icon_item_id:4][name:24]
//   result : e_storage_partition_result (0 = rien à signaler).
// Envoyée avant la liste du coffre principal et après chaque opération.
struct PACKET_ZC_MOONLIGHT_STORAGE_PARTITION_DEFS_entry {
	uint8 id;
	uint8 order;
	uint16 size;
	uint32 icon_item_id;
	char name[NAME_LENGTH];
} __attribute__((packed));

struct PACKET_ZC_MOONLIGHT_STORAGE_PARTITION_DEFS {
	int16 packetType;
	int16 packetLength;
	uint8 result;
	uint8 count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_STORAGE_PARTITION_DEFS, 0x0f75);

// CZ (client -> server): une opération du gestionnaire. Fixe 37.
// Layout: [packetType:2][packetLength:2][op:1][id:1][order:1][size:2][icon_item_id:4][name:24]
//   op : e_storage_partition_op. Les champs que l'opération ne lit pas sont
//   ignorés. Le serveur répond par ZC 0x0F75.
struct PACKET_CZ_MOONLIGHT_STORAGE_PARTITION_EDIT {
	int16 packetType;
	int16 packetLength;
	uint8 op;
	uint8 id;
	uint8 order;
	uint16 size;
	uint32 icon_item_id;
	char name[NAME_LENGTH];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_STORAGE_PARTITION_EDIT, 0x0f76);

// ── Favoris du coffre de compte (lot 5, F1) ─────────────────────────────────
//
// Un drapeau PAR PILE, gardé par le serveur (`storage`.`favorite`) et porté par la
// liste du coffre (`PlaceETCTab`). Il suit l'objet entre le sac et le coffre.
// 🔴 SESSIONS VÉRIFIÉES SEULEMENT, après MOONCLIENT_RULE_STORAGE_FAVORITES.

// CZ (client -> server): une case du coffre OUVERT devient favorite ou non. Fixe 7.
// Layout: [packetType:2][packetLength:2][index:2][favorite:1]
struct PACKET_CZ_MOONLIGHT_STORAGE_FAVORITE {
	int16 packetType;
	int16 packetLength;
	uint16 index;
	uint8 favorite;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_STORAGE_FAVORITE, 0x0f77);

// ZC (server -> client): le drapeau d'une case. Fixe 7, même disposition.
struct PACKET_ZC_MOONLIGHT_STORAGE_FAVORITE {
	int16 packetType;
	int16 packetLength;
	uint16 index;
	uint8 favorite;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_STORAGE_FAVORITE, 0x0f78);

// CZ (client -> server): la reprise, une fois, des favoris que le client gardait
// par identifiant d'objet. VARIABLE.
// Layout: [packetType:2][packetLength:2][count:2] puis count * [item_id:4]
struct PACKET_CZ_MOONLIGHT_STORAGE_FAVORITE_IMPORT {
	int16 packetType;
	int16 packetLength;
	uint16 count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_STORAGE_FAVORITE_IMPORT, 0x0f79);

// ── [Stingor] Armurerie (CZ 0x0F7A, ZC 0x0F7B à 0x0F88) ─────────────────────
//
// L'armurerie range l'équipement d'un COMPTE MOONLIGHT (src/map/armory.hpp).
// 🔴 SESSIONS VÉRIFIÉES SEULEMENT, et le client n'envoie rien avant d'avoir lu
// MOONCLIENT_RULE_ARMORY.
//
// La liste part UNE fois, à l'ouverture, en morceaux : 0x0F7B, autant de 0x0F7C
// qu'il en faut, 0x0F7D. Ensuite seules des DIFFÉRENCES partent (0x0F7E,
// 0x0F7F), et un VERDICT par commande (0x0F80). Tant que la session tient
// l'armurerie, aucun autre compte de jeu ne la modifie : les différences
// suffisent.
//
// Les SETS suivent la même règle : leur liste part à l'ouverture (0x0F81,
// après la fin de la liste des pièces), puis seules des différences partent
// (0x0F82 un set ajouté ou changé, 0x0F83 un set supprimé).
//
// 🔴 Un paquet ne désigne que ce que son émetteur porte : une place de son sac,
// un numéro local (`piece_no`, `set_no`) de son compte Moonlight, ou une place
// de set. Aucun `unique_id`,
// aucun identifiant de compte ou de personnage ne passe, ni dans un sens ni
// dans l'autre : qui tient une pièce se dit par son NOM.

// Les commandes du CZ 0x0F7A. ⚠ Valeurs sur le fil : on AJOUTE en fin.
enum e_moonlight_armory_cmd : uint8 {
	MOONLIGHT_ARMORY_CMD_OPEN = 0,       ///< prendre l'armurerie et en recevoir la liste ; `arg` = numéro de l'ouverture, choisi par le client, jamais nul, que le serveur ne lit pas et rend tel quel dans tous les verdicts de cette ouverture (refus et TOO_FAST compris) : le client y rattache chaque réponse
	MOONLIGHT_ARMORY_CMD_CLOSE,          ///< la rendre ; `arg` ignoré, AUCUNE réponse
	MOONLIGHT_ARMORY_CMD_DEPOSIT,        ///< arg = place du sac, numérotée comme dans les trames d'objets
	MOONLIGHT_ARMORY_CMD_DEPOSIT_PIECE,  ///< arg = piece_no d'une pièce SORTIE, que le serveur cherche dans le sac de l'émetteur
	MOONLIGHT_ARMORY_CMD_WITHDRAW,       ///< arg = piece_no d'une pièce rangée
	MOONLIGHT_ARMORY_CMD_DEPOSIT_UNWORN, ///< ranger l'équipement non porté du sac, un LOT à la fois ; `arg` ignoré
	MOONLIGHT_ARMORY_CMD_SET_CREATE,     ///< arg = genre | MOONLIGHT_ARMORY_SET_CREATE_FROM_WORN ; suivi de name[24]
	MOONLIGHT_ARMORY_CMD_SET_RENAME,     ///< arg = set_no ; suivi de name[24]
	MOONLIGHT_ARMORY_CMD_SET_DELETE,     ///< arg = set_no ; aucune pièce ne disparaît
	MOONLIGHT_ARMORY_CMD_SET_PLACE,      ///< arg = set_no | slot << 16 ; suivi de piece_no:4, la pièce qui tient désormais la place
	MOONLIGHT_ARMORY_CMD_SET_CLEAR,      ///< arg = set_no | slot << 16 ; la place redevient libre
	MOONLIGHT_ARMORY_CMD_SET_TAKE,       ///< arg = set_no ; les pièces rangées du set vont au sac
	MOONLIGHT_ARMORY_CMD_SET_WEAR,       ///< arg = set_no | MOONLIGHT_ARMORY_SET_WEAR_STORE_REPLACED ; les mêmes, puis le personnage porte le set
	MOONLIGHT_ARMORY_CMD_SET_STORE,      ///< arg = set_no ; ce que l'émetteur a du set, porté ou au sac, retourne à l'armurerie
	MOONLIGHT_ARMORY_CMD_LOOKS,          ///< recevoir la collection de looks ; `arg` ignoré, à 0
	MOONLIGHT_ARMORY_CMD_FAVORITE,       ///< arg = 1 poser l'étoile, 0 la retirer ; suivi de piece_no:4, la pièce
	MOONLIGHT_ARMORY_CMD_SET_COPY,       ///< arg = set_no du set copié ; suivi de name[24], le nom de la copie
	// Les commandes qui suivent ne partent qu'après MOONCLIENT_RULE_ARMORY_ORGANIZE.
	MOONLIGHT_ARMORY_CMD_WITHDRAW_MANY,  ///< arg = numéro de la requête, rendu tel quel ; suivi de n × piece_no:4, des pièces rangées
	MOONLIGHT_ARMORY_CMD_DEPOSIT_MANY,   ///< arg = numéro de la requête, rendu tel quel ; suivi de n × place:4, des places du sac numérotées comme dans les trames d'objets
	MOONLIGHT_ARMORY_CMD_SET_STYLE,      ///< arg = set_no | color << 16 | flags << 24 (MOONLIGHT_ARMORY_SET_STYLE_LOCKED) ; la marque et le verrou du set
	MOONLIGHT_ARMORY_CMD_SET_MOVE,       ///< arg = set_no | before_no << 16 ; le set va juste avant `before_no`, en fin de grille si 0
	MOONLIGHT_ARMORY_CMD_LOG,            ///< arg = lignes voulues (1..MOONLIGHT_ARMORY_LOG_PAGE) ; suivi de before:8, le curseur
	// Les commandes qui suivent ne partent qu'après MOONCLIENT_RULE_ARMORY_WARDROBE,
	// et d'une session qui a annoncé la garde-robe (MOONLIGHT_ARMORY_LOOKS_WARDROBE).
	MOONLIGHT_ARMORY_CMD_LOOK_WEAR,      ///< arg = place (e_armory_wardrobe_place) ; suivi de nameid:4, un costume du look
	MOONLIGHT_ARMORY_CMD_LOOK_REMOVE,    ///< arg = place ; la place redevient libre
	MOONLIGHT_ARMORY_CMD_LOOK_UNLOCK,    ///< arg = piece_no d'une pièce rangée, que le déblocage lie au compte
	MOONLIGHT_ARMORY_CMD_MAX,
};

// Les drapeaux de `arg`, au-dessus de ce qu'il désigne.
//   SET_CREATE : l'octet bas est le genre (e_armory_set_kind) ; le drapeau
//   demande de photographier ce que le personnage porte, sans rien déplacer.
//   SET_WEAR : le drapeau envoie à l'armurerie les pièces que le set remplace
//   (sinon elles restent au sac).
#define MOONLIGHT_ARMORY_SET_CREATE_FROM_WORN 0x100
#define MOONLIGHT_ARMORY_SET_WEAR_STORE_REPLACED 0x10000
// Le `piece_no` du verdict de SET_WEAR : le numéro du set sur ses 16 bits bas,
// puis, des pièces que le set a remplacées et qui sont restées au sac, leur
// nombre (octet 2, borné à 255 ; un exemplaire présent deux fois compte une
// fois) et ce qui les a retenues (octet 3). L'octet 3 est un e_armory_result,
// n'importe lequel sauf OK, choisi dans cet ordre : FAIL (la base), puis le
// refus propre à une pièce, le premier rencontré, tel qu'un dépôt de cette
// pièce le rendrait (BOUND, RENTAL, NOT_STORABLE, NO_UNIQUE_ID, EQUIP_SWITCH,
// DUPLICATE…),
// puis FULL, puis COSTUMES_FULL. Une pièce favorite n'est pas proposée au
// rangement et ne compte pas : ni dans le nombre, ni dans la raison.
// Les deux octets valent 0 si tout est rangé ou si le drapeau manque.
#define MOONLIGHT_ARMORY_SET_WEAR_KEPT_SHIFT 16
#define MOONLIGHT_ARMORY_SET_WEAR_KEPT_RESULT_SHIFT 24

// Ce que le client sait lire, dans l'OPEN de 13 octets (`features`). Un bit que
// le serveur ne connaît pas est ignoré ; un OPEN de 9 octets n'en pose aucun.
#define MOONLIGHT_ARMORY_FEATURE_SET_STYLE 0x01 ///< le client lit le 0x0F86
// Le drapeau de SET_STYLE, dans l'octet 3 de `arg` : le set est verrouillé.
#define MOONLIGHT_ARMORY_SET_STYLE_LOCKED 0x01
#define MOONLIGHT_ARMORY_SET_STYLE_COLOR_SHIFT 16
#define MOONLIGHT_ARMORY_SET_STYLE_FLAGS_SHIFT 24
// SET_MOVE : le set devant lequel le set va, au-dessus des 16 bits du numéro.
#define MOONLIGHT_ARMORY_SET_MOVE_BEFORE_SHIFT 16
// Les entrées d'un WITHDRAW_MANY ou d'un DEPOSIT_MANY, au plus. Chacune coûte
// deux (retrait) ou trois (dépôt) requêtes SQL synchrones, et un dépôt une de
// plus pour juger ses pièces portées : la borne tient le geste sous le budget
// de cadence de l'armurerie.
#define MOONLIGHT_ARMORY_MANY_MAX 16
// Le `piece_no` du verdict de WITHDRAW_MANY et DEPOSIT_MANY : le rang (1..n)
// de la première entrée refusée sur ses 16 bits bas, puis l'arrêt du lot : le
// rang de l'entrée dont le refus l'a arrêté (octet 2) et ce refus (octet 3, un
// e_armory_result, jamais OK). Les deux octets valent 0 si le lot a jugé toute
// sa liste. Sans refus propre à une pièce avant l'arrêt, les deux rangs sont
// égaux, et `result` est le refus de l'octet 3. Un refus qui précède la
// première entrée (la garde, la lecture des pièces portées) arrête au rang 1.
#define MOONLIGHT_ARMORY_MANY_STOP_SHIFT 16
#define MOONLIGHT_ARMORY_MANY_STOP_RESULT_SHIFT 24
// Les lignes qu'une commande LOG rend au plus.
#define MOONLIGHT_ARMORY_LOG_PAGE 50

// Où est une pièce, pour QUI REÇOIT l'entrée.
enum e_moonlight_armory_where : uint8 {
	MOONLIGHT_ARMORY_WHERE_STORED = 0, ///< rangée
	MOONLIGHT_ARMORY_WHERE_ON_ME,      ///< sortie, et dans le sac du personnage connecté (portée ou non)
	MOONLIGHT_ARMORY_WHERE_AWAY,       ///< sortie, et pas dans ce sac : `holder` nomme qui l'a prise
};

enum e_moonlight_armory_entry_flag : uint8 {
	MOONLIGHT_ARMORY_ENTRY_WEARABLE = 0x01, ///< le personnage connecté peut la porter : job, niveau, sexe
	MOONLIGHT_ARMORY_ENTRY_COSTUME = 0x02,  ///< la ligne compte sous le plafond des costumes (`max_costumes`), sinon sous celui des pièces
	MOONLIGHT_ARMORY_ENTRY_IN_STORAGE = 0x04, ///< AWAY sortie par ce compte de jeu, et dans son storage : elle se reprend de là, pas d'un autre personnage
	MOONLIGHT_ARMORY_ENTRY_IN_CART = 0x08,    ///< AWAY, et dans le cart du personnage connecté
};

// CZ (client -> server): une commande. VARIABLE, 9 octets au moins.
// Layout: [packetType:2][packetLength:2][cmd:1][arg:4]
//   Chaque commande sauf CLOSE reçoit UN verdict 0x0F80, après ses différences.
//   DEPOSIT_UNWORN range au plus MOONLIGHT_ARMORY_UNWORN_BATCH pièces et dit
//   dans son verdict combien restent : le client la renvoie tant qu'il en
//   reste et que le lot précédent a rangé quelque chose.
//   Les costumes ont leur plafond, à part de celui des pièces : un dépôt
//   refusé par celui des costumes rend COSTUMES_FULL (28), par celui des
//   pièces FULL (12). DEPOSIT_UNWORN juge chaque pièce sous le plafond de sa
//   famille : l'une pleine n'empêche pas l'autre de se ranger ; ce qu'un
//   plafond retient reste au sac et compte dans `remaining`, et le verdict
//   dit FULL si une pièce a buté, sinon COSTUMES_FULL si un costume a buté.
//   SET_CREATE photographié reste d'un bloc : une famille pleine le refuse.
//   ⚠ Une commande hors cadence reçoit TOO_FAST, mais ce verdict a lui-même
//   une cadence (deux par seconde) : un client qui inonde n'obtient plus rien,
//   et lève de lui-même l'attente d'une commande restée sans verdict.
//   Un geste qui range (DEPOSIT, DEPOSIT_PIECE, DEPOSIT_UNWORN, DEPOSIT_MANY,
//   SET_STORE, SET_WEAR qui range ce qu'il remplace) n'écrit rien tant que le
//   sac de la session n'est pas sauvegardé : une pièce reçue depuis la dernière
//   sauvegarde accusée n'est pas encore en base. Le serveur demande la
//   sauvegarde et ATTEND son accusé avant d'exécuter le geste ; les commandes
//   suivantes attendent derrière lui, et les verdicts partent dans l'ordre ;
//   seul un refus de cadence, jugé à l'arrivée de la commande, part aussitôt.
//   Le client n'en voit qu'un verdict plus lent, de l'ordre d'un aller-retour
//   au char-server. Au-delà de trois secondes, le geste s'exécute et refuse :
//   UNAVAILABLE, rien n'a bougé, le geste se réessaie ; SET_WEAR, lui, porte
//   le set, et seules les pièces qu'il remplace restent au sac, UNAVAILABLE
//   dans l'octet 3 de son verdict. Au-delà de huit commandes en attente,
//   chacune reçoit TOO_FAST ; une fermeture qui en suit une autre en file est
//   ignorée. Pendant un changement de carte, les commandes qui attendent
//   attendent l'arrivée sur la carte ; la borne passée avant, chacune reçoit
//   UNAVAILABLE sans rien faire.
//   Une pièce sans `unique_id` (0) n'entre pas, par aucun chemin : NO_UNIQUE_ID
//   (30), refus propre à la pièce, jugé après NOT_STORABLE. Le serveur ne lui
//   en pose aucun ; elle en reçoit un en passant par le storage ou le chariot.
//
// Les commandes des sets :
//   Un set a deux étages de dix places : `slot = étage * 10 + place`, étage 0
//   Général, 1 Costume ; la place est le rang du bit d'emplacement (0 coiffe
//   basse, 1 arme, 2 cape, 3 accessoire, 4 armure, 5 bouclier, 6 chaussures,
//   7 accessoire, 8 coiffe haute, 9 coiffe du milieu). L'étage Costume n'a que
//   les places 0, 2, 8 et 9.
//   SET_CREATE, SET_RENAME et SET_COPY portent le nom à la suite (33 octets
//   en tout), SET_PLACE et FAVORITE le numéro de la pièce (13 octets).
//   SET_COPY recopie le set `arg` sous ce nom : même genre, même job, mêmes
//   pièces à chaque place, en fin de grille. Aucune ligne de pièce ne naît ;
//   une place dont la pièce est sortie, ou disparue, se recopie telle quelle.
//   Deux sets du même nom sont permis. Refus : BAD_NAME, NO_SET, SETS_FULL.
//   Une copie faite reçoit un 0x0F82, puis son verdict.
//
// L'étoile (FAVORITE) :
//   L'étoile d'une pièce est le drapeau favori de l'objet, celui du sac et du
//   storage. Elle se lit dans l'entrée, `item.Flag.PlaceETCTab` : pour une
//   pièce WHERE_ON_ME celle de l'objet du sac, sinon celle de la ligne. Une
//   pièce WHERE_AWAY montre l'étoile qu'elle avait en sortant. Elle suit la
//   pièce : un dépôt explicite range un favori avec son étoile, un retrait le
//   rend favori au sac (0x0B41 `favorite`). DEPOSIT_UNWORN et les pièces que
//   SET_WEAR remplace laissent les favoris au sac ; SET_STORE range ceux du set.
//   FAVORITE sur une pièce rangée change sa ligne ; sur une pièce WHERE_ON_ME,
//   l'objet du sac, comme 0x0907, et le serveur l'envoie aussi en 0x0908.
//   ⚠ 0x0907 et 0x0908 disent l'étoile À L'ENVERS : leur octet `favorite`
//   vaut 0 pour un objet étoilé, 1 pour un objet ordinaire.
//   Une étoile changée reçoit un 0x0F7E (après le 0x0908), puis son verdict ;
//   une étoile déjà dans l'état demandé ne reçoit que le verdict. Refus :
//   UNAVAILABLE (armurerie coupée), NO_ACCOUNT, NOT_OPEN, NO_PIECE (inconnue,
//   ou reprise et citée par aucun set), PIECE_AWAY (sortie ailleurs, ou à
//   trancher), FAIL (`arg` > 1, trame courte, la base, ou la ligne changée
//   sous la commande).
//   Ni un échange en cours ni l'absence du char-server ne la refusent.
//
// L'ouverture (OPEN) :
//   9 octets, ou 13 : [cmd][arg][features:4], les MOONLIGHT_ARMORY_FEATURE_*
//   que le client sait lire. Le serveur ne lit `features` que dans la trame
//   d'ouverture, et s'en souvient jusqu'à la fermeture.
//
// Les gestes groupés (WITHDRAW_MANY, DEPOSIT_MANY) :
//   Longueur 9 + 4n, 1 ≤ n ≤ MOONLIGHT_ARMORY_MANY_MAX ; autre chose rend FAIL
//   sans rien faire. Chaque entrée suit le geste unitaire (WITHDRAW, DEPOSIT),
//   ses refus compris, dans l'ordre de la liste : le poids et les cases du sac
//   se jugent avant chaque pièce. Une pièce faite reste faite.
//   Un refus propre à l'entrée passe à la suivante : NO_PIECE, PIECE_AWAY,
//   ALREADY_STORED, NOT_IN_BAG, NOT_EQUIPMENT, RENTAL, BOUND, EQUIP_SWITCH,
//   NOT_STORABLE, NO_UNIQUE_ID, DUPLICATE, ITEM_GONE, EQUIP_LOCKED, FULL,
//   COSTUMES_FULL ;
//   ITEM_GONE dit aussi une place vide, hors du sac, ou que le script de
//   retrait d'une pièce a vidée ; EQUIP_LOCKED, une pièce qu'un tel script a
//   mise sur le personnage. Tout autre refus arrête le lot (FAIL de la base,
//   UNAVAILABLE, NOT_OPEN, BUSY, INVENTORY_FULL, OVERWEIGHT…), et le verdict
//   le dit à part du premier refus (MOONLIGHT_ARMORY_MANY_STOP_SHIFT) : un
//   client n'envoie pas la suite d'un groupe arrêté.
//   Dans un DEPOSIT_MANY, les pièces portées quittent le personnage AVANT le
//   premier dépôt, chacune jugée d'abord comme à son rang : un refus ne
//   déshabille personne. Un refus qui arrête le lot ensuite les laisse au sac,
//   dévêtues.
//   Chaque pièce faite reçoit sa différence (0x0F7E, ou 0x0F7F pour une pièce
//   reprise hors de tout set), puis UN verdict : voir 0x0F80.
//   Un dépôt range un favori avec son étoile, comme DEPOSIT.
//
// Les attributs d'un set (SET_STYLE, SET_MOVE) :
//   SET_STYLE pose la marque (`color`, un octet que le serveur garde sans
//   l'interpréter : la palette est celle du client) et le verrou. Un autre bit
//   de `flags` rend FAIL. Un set VERROUILLÉ refuse SET_PLACE, SET_CLEAR,
//   SET_RENAME et SET_DELETE : SET_LOCKED vient après les refus qui ne lisent
//   pas le set (UNAVAILABLE, NO_ACCOUNT, NOT_OPEN, BUSY, BAD_NAME, BAD_PLACE
//   d'une place hors grille, NO_PIECE d'un SET_PLACE à piece_no 0) et après
//   NO_SET ; ceux qui jugent la pièce (BAD_PLACE d'un étage, NO_PIECE d'une
//   pièce inconnue) viennent après lui ;
//   SET_TAKE, SET_WEAR, SET_STORE, SET_COPY, SET_STYLE et SET_MOVE restent
//   permis. Une copie garde la marque et naît déverrouillée.
//   Un set changé reçoit un 0x0F82 (puis un 0x0F86 si le client le lit),
//   puis son verdict ; un set déjà dans l'état demandé, le verdict seul.
//   SET_MOVE met le set juste avant `before_no`, ou en fin de grille, puis
//   renumérote les rangs (`order`) de tous les sets de 1 à n, d'une écriture :
//   chaque set dont le rang change reçoit un 0x0F82 (et un 0x0F86). Un set
//   neuf prend son numéro pour rang : il va en fin de grille.
//   Refus : NOT_OPEN, NO_SET (l'un des deux sets n'existe pas), FAIL.
//   `before_no` égal au set : OK, rien ne bouge.
//
// Le journal (LOG) :
//   17 octets : [cmd][arg][before:8]. `before` vaut 0 pour les lignes les plus
//   récentes, sinon le `cursor` de la plus ancienne ligne déjà reçue. `arg`
//   hors de 1..MOONLIGHT_ARMORY_LOG_PAGE, ou une trame courte, rend FAIL.
//   Il faut tenir l'armurerie (NOT_OPEN). La réponse : un 0x0F87, puis le
//   verdict. Seul le compte Moonlight de la session se lit.
//   Les lignes vont de la plus récente à la plus ancienne. L'en-tête d'un geste
//   d'ensemble (SET_TAKE, DEPOSIT_MANY…) porte le plus petit `cursor` de ses
//   lignes : il arrive APRÈS ses pièces, et une page peut couper un geste. Le
//   client rattache une ligne à son geste par `cause`, sur plusieurs pages.
//
//   SET_TAKE et SET_WEAR refusent D'UN BLOC si les cases libres ou le poids
//   manquent (INVENTORY_FULL, OVERWEIGHT) : rien ne bouge. Une pièce absente,
//   ou que le personnage ne peut pas porter, n'empêche pas le reste : elle se
//   compte dans `remaining` du verdict.
struct PACKET_CZ_MOONLIGHT_ARMORY_CMD {
	int16 packetType;
	int16 packetLength;
	uint8 cmd;   ///< e_moonlight_armory_cmd
	uint32 arg;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_ARMORY_CMD, 0x0f7a);

// La même commande, suivie d'un nom de set. 33 octets.
//   name : 24 octets d'UTF-8 au plus, complétés de zéros ; aucun terminateur
//   n'est exigé à 24 octets. Le serveur ôte les blancs des bords et refuse
//   (BAD_NAME) un nom vide, mal formé ou porteur d'un caractère de contrôle.
struct PACKET_CZ_MOONLIGHT_ARMORY_CMD_name {
	int16 packetType;
	int16 packetLength;
	uint8 cmd;
	uint32 arg;
	char name[24];
} __attribute__((packed));

// La même commande, suivie d'un numéro de pièce. 13 octets.
struct PACKET_CZ_MOONLIGHT_ARMORY_CMD_piece {
	int16 packetType;
	int16 packetLength;
	uint8 cmd;
	uint32 arg;
	uint32 piece_no;
} __attribute__((packed));

// L'ouverture, suivie de ce que le client sait lire. 13 octets.
struct PACKET_CZ_MOONLIGHT_ARMORY_CMD_open {
	int16 packetType;
	int16 packetLength;
	uint8 cmd;
	uint32 arg;
	uint32 features; ///< MOONLIGHT_ARMORY_FEATURE_*
} __attribute__((packed));

// Un geste groupé, suivi de sa liste. 9 + 4n octets.
struct PACKET_CZ_MOONLIGHT_ARMORY_CMD_many {
	int16 packetType;
	int16 packetLength;
	uint8 cmd;
	uint32 arg;
	uint32 entries[]; ///< des piece_no (WITHDRAW_MANY) ou des places du sac (DEPOSIT_MANY)
} __attribute__((packed));

// La lecture du journal, suivie du curseur. 17 octets.
struct PACKET_CZ_MOONLIGHT_ARMORY_CMD_log {
	int16 packetType;
	int16 packetLength;
	uint8 cmd;
	uint32 arg;
	uint64 before;
} __attribute__((packed));

// Le nombre de pièces qu'un DEPOSIT_UNWORN range au plus. Chaque dépôt coûte
// jusqu'à cinq requêtes SQL synchrones : le lot borne le temps pendant lequel
// le map-server ne sert personne d'autre.
#define MOONLIGHT_ARMORY_UNWORN_BATCH 24

// Une pièce, dans la liste comme dans une différence. 75 octets.
//   piece_no : le numéro local, celui que les commandes renvoient.
//   where    : e_moonlight_armory_where.
//   holder   : pour WHERE_AWAY, le rang (1..n) du nom dans la table du 0x0F7B ;
//              0 si personne n'est nommé (personnage supprimé). 0 ailleurs.
//   flags    : e_moonlight_armory_entry_flag.
//   item     : l'objet, à la forme des listes d'équipement.
//     index     : pour WHERE_ON_ME, la place du sac qui la porte, numérotée
//                 comme dans les trames d'objets ; 0 sinon.
//     WearState : pour WHERE_ON_ME, où elle est portée ; 0 sinon.
//     location  : les emplacements où CE personnage la porterait.
//     Flag.PlaceETCTab : l'étoile de la pièce, le bit 2 (0x04) du dernier
//                 octet, après IsIdentified et IsDamaged (voir FAVORITE au 0x0F7A).
//     Pour WHERE_ON_ME, l'objet est celui du SAC à l'instant de l'envoi, pas
//     celui que la ligne gardait.
//   ⚠ `index` et `WearState` sont une photo : le serveur ne les renvoie pas
//   quand le sac bouge. Le client suit son sac par ses trames d'objets.
struct PACKET_ZC_MOONLIGHT_ARMORY_entry {
	uint32 piece_no;
	uint8 where;
	uint8 holder;
	uint8 flags;
	struct EQUIPITEM_INFO item;
} __attribute__((packed));

// ZC (server -> client): le DÉBUT de la liste. VARIABLE, 11 octets au moins.
// Layout: [packetType:2][packetLength:2][total:2][max_pieces:2][max_costumes:2][holder_count:1]
//         puis holder_count * [name:24]
//   total        : le nombre d'entrées que les 0x0F7C vont porter, les deux
//                  familles ensemble.
//   max_pieces   : le plafond des pièces qui ne sont pas des costumes.
//   max_costumes : le plafond des costumes. Chaque plafond compte les lignes
//                  de sa famille, sorties comprises ; une entrée dit la sienne
//                  par MOONLIGHT_ARMORY_ENTRY_COSTUME, et le client compte
//                  chaque famille par ses entrées et ses différences.
//   holder_count : les noms de qui tient une pièce WHERE_AWAY ; le rang d'un
//                  nom (1 pour le premier) est le `holder` des entrées.
// Le client vide sa liste en le recevant.
struct PACKET_ZC_MOONLIGHT_ARMORY_LIST_START_holder {
	char name[NAME_LENGTH];
} __attribute__((packed));

struct PACKET_ZC_MOONLIGHT_ARMORY_LIST_START {
	int16 packetType;
	int16 packetLength;
	uint16 total;
	uint16 max_pieces;
	uint16 max_costumes;
	uint8 holder_count;
	struct PACKET_ZC_MOONLIGHT_ARMORY_LIST_START_holder holders[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_LIST_START, 0x0f7b);

// ZC (server -> client): un MORCEAU de la liste. VARIABLE.
// Layout: [packetType:2][packetLength:2][count:2] puis count * entrée (75)
//   436 entrées au plus par trame de 32 767 octets, par piece_no croissant.
struct PACKET_ZC_MOONLIGHT_ARMORY_LIST {
	int16 packetType;
	int16 packetLength;
	uint16 count;
	struct PACKET_ZC_MOONLIGHT_ARMORY_entry entries[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_LIST, 0x0f7c);

// ZC (server -> client): la FIN de la liste. Fixe 6.
// Layout: [packetType:2][packetLength:2][total:2]
//   total : le nombre d'entrées envoyées. S'il diffère de ce que le client a
//   reçu, sa liste est incomplète et il redemande l'ouverture.
struct PACKET_ZC_MOONLIGHT_ARMORY_LIST_END {
	int16 packetType;
	int16 packetLength;
	uint16 total;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_LIST_END, 0x0f7d);

// ZC (server -> client): une différence, la pièce AJOUTÉE ou CHANGÉE. Fixe 79.
// Layout: [packetType:2][packetLength:2] puis une entrée (75)
//   Le client remplace l'entrée de ce piece_no, ou l'ajoute. `holder` y vaut
//   toujours 0 : une différence ne naît que d'un geste de la session.
struct PACKET_ZC_MOONLIGHT_ARMORY_PIECE {
	int16 packetType;
	int16 packetLength;
	struct PACKET_ZC_MOONLIGHT_ARMORY_entry entry;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_PIECE, 0x0f7e);

// ZC (server -> client): une différence, la pièce RETIRÉE de la liste. Fixe 8.
// Layout: [packetType:2][packetLength:2][piece_no:4]
//   Une pièce hors set qui sort perd sa ligne : son numéro ne reviendra pas.
struct PACKET_ZC_MOONLIGHT_ARMORY_PIECE_GONE {
	int16 packetType;
	int16 packetLength;
	uint32 piece_no;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_PIECE_GONE, 0x0f7f);

// ZC (server -> client): le verdict d'une commande. Fixe 18.
// Layout: [packetType:2][packetLength:2][cmd:1][result:1][arg:4][piece_no:4][count:2][remaining:2]
//   cmd, arg  : la commande jugée et son argument, rendus tels quels.
//   result    : e_armory_result (armory.hpp), 0 = fait.
//   piece_no  : la pièce du geste, 0 s'il n'en a pas (ouverture, lot, refus
//               d'un dépôt par place) ; pour FAVORITE, la pièce visée, tout
//               refus compris (TOO_FAST et `arg` > 1 aussi) : le client y
//               rattache le verdict. 0 seulement si la trame est trop courte
//               pour porter `piece_no`. Pour une commande de set, le NUMÉRO DU SET : celui
//               que SET_CREATE ou SET_COPY vient de créer, celui visé sinon ;
//               0 après un refus de SET_CREATE ou de SET_COPY ; pour SET_STYLE
//               et SET_MOVE, le set visé. Pour WITHDRAW_MANY et DEPOSIT_MANY,
//               le rang (1..n) de la première entrée refusée, 0 si toutes sont
//               faites, et au-dessus de ses 16 bits l'arrêt du lot et sa
//               raison (MOONLIGHT_ARMORY_MANY_STOP_SHIFT et
//               _STOP_RESULT_SHIFT) ; 0 entier pour un refus qui ne lit pas
//               la liste (TOO_FAST, trame mal formée). SET_WEAR y ajoute, au-dessus
//               de ses 16 bits, les pièces remplacées restées au sac et ce
//               qui les a retenues (MOONLIGHT_ARMORY_SET_WEAR_KEPT_SHIFT et
//               _KEPT_RESULT_SHIFT, qui disent l'ordre des raisons). Une
//               pièce favorite n'est pas proposée au rangement et ne compte
//               pas.
//   count     : OPEN, les entrées de la liste ; DEPOSIT_UNWORN, les pièces
//               rangées par ce lot ; 1 pour un dépôt ou un retrait fait ;
//               SET_CREATE, les places photographiées ; SET_COPY, les places
//               recopiées ; SET_TAKE, SET_WEAR et SET_STORE, les pièces que le
//               geste a déplacées ou habillées ; FAVORITE, 1 si l'étoile a
//               changé ; WITHDRAW_MANY et DEPOSIT_MANY, les pièces faites ;
//               SET_STYLE, 1 si le set a changé ; SET_MOVE, les sets dont le
//               rang a changé ; LOG, les lignes du 0x0F87 ; 0 sinon.
//   result    : pour WITHDRAW_MANY et DEPOSIT_MANY, le PREMIER refus, OK si
//               toutes les entrées sont faites ; le refus qui a arrêté le lot
//               se lit dans `piece_no`.
//   remaining : WITHDRAW_MANY et DEPOSIT_MANY, les entrées non faites
//               (refusées, ou laissées après un refus qui arrête le lot) ;
//               LOG, 1 s'il reste des lignes plus anciennes ;
//               DEPOSIT_UNWORN, les pièces acceptables restées au sac ;
//               SET_CREATE, les pièces portées que l'armurerie refuse ;
//               SET_TAKE, SET_WEAR et SET_STORE, les pièces du set que le
//               geste a laissées (absentes, non portables, refusées) ; 0 sinon.
// Il part APRÈS les trames d'objets et les différences du geste. Un refus ne
// change rien : ni liste ni différence ne le suivent.
struct PACKET_ZC_MOONLIGHT_ARMORY_VERDICT {
	int16 packetType;
	int16 packetLength;
	uint8 cmd;
	uint8 result;
	uint32 arg;
	uint32 piece_no;
	uint16 count;
	uint16 remaining;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_VERDICT, 0x0f80);

// Un set, dans la liste comme dans une différence. 111 octets.
//   set_no : le numéro local, celui que les commandes renvoient ; jamais réattribué.
//   kind   : e_armory_set_kind, 0 Général, 1 Costume.
//   order  : le rang dans la grille ; le numéro départage.
//   job    : la classe du personnage qui l'a photographié à l'étage Général,
//            0xFFFF si le set n'est fait pour aucun job.
//   name   : 24 octets d'UTF-8 au plus, complétés de zéros, SANS terminateur
//            quand le nom en fait 24.
//   pieces : le piece_no de chaque place, 0 pour une place libre, à l'indice
//            `slot = étage * 10 + place`. L'état d'une place est celui de sa
//            pièce : il ne s'envoie pas à part. Un numéro que la liste des
//            pièces ne connaît pas est une pièce disparue.
struct PACKET_ZC_MOONLIGHT_ARMORY_set_entry {
	uint16 set_no;
	uint8 kind;
	uint16 order;
	uint16 job;
	char name[24];
	uint32 pieces[20];
} __attribute__((packed));

// ZC (server -> client): la liste des sets. VARIABLE.
// Layout: [packetType:2][packetLength:2][max_sets:2][count:2] puis count * set (111)
//   Part à l'ouverture, APRÈS le 0x0F7D qui clôt la liste des pièces et avant
//   le verdict d'OPEN. Le client vide ses sets en le recevant.
struct PACKET_ZC_MOONLIGHT_ARMORY_SET_LIST {
	int16 packetType;
	int16 packetLength;
	uint16 max_sets;
	uint16 count;
	struct PACKET_ZC_MOONLIGHT_ARMORY_set_entry sets[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_SET_LIST, 0x0f81);

// ZC (server -> client): une différence, le set AJOUTÉ ou CHANGÉ. Fixe 115.
// Layout: [packetType:2][packetLength:2] puis un set (111)
//   Le client remplace le set de ce set_no, ou l'ajoute. Il part après les
//   différences de pièces du même geste, avant le verdict.
struct PACKET_ZC_MOONLIGHT_ARMORY_SET {
	int16 packetType;
	int16 packetLength;
	struct PACKET_ZC_MOONLIGHT_ARMORY_set_entry set;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_SET, 0x0f82);

// ZC (server -> client): une différence, le set SUPPRIMÉ. Fixe 6.
// Layout: [packetType:2][packetLength:2][set_no:2]
struct PACKET_ZC_MOONLIGHT_ARMORY_SET_GONE {
	int16 packetType;
	int16 packetLength;
	uint16 set_no;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_SET_GONE, 0x0f83);

// La marque et le verrou d'un set. 4 octets.
//   flags : MOONLIGHT_ARMORY_SET_STYLE_LOCKED.
struct PACKET_ZC_MOONLIGHT_ARMORY_set_style {
	uint16 set_no;
	uint8 color;
	uint8 flags;
} __attribute__((packed));

// ZC (server -> client): la marque et le verrou des sets. VARIABLE.
// Layout: [packetType:2][packetLength:2][count:2] puis count * style (4)
//   🔴 Ne part qu'à une session dont l'OPEN a posé
//   MOONLIGHT_ARMORY_FEATURE_SET_STYLE : un client du lot 20 n'en reçoit aucun.
//   Il COMPLÈTE les trames de sets, qui ne changent pas : il suit le 0x0F81
//   d'une ouverture (tous les sets, dans le même ordre) et chaque 0x0F82 (ce
//   set seul), avant le verdict. Un set que le client ne connaît pas s'ignore.
struct PACKET_ZC_MOONLIGHT_ARMORY_SET_STYLE {
	int16 packetType;
	int16 packetLength;
	uint16 count;
	struct PACKET_ZC_MOONLIGHT_ARMORY_set_style styles[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_SET_STYLE, 0x0f86);

// Une ligne du journal. 148 octets.
//   cursor      : le numéro de la ligne, opaque : la page suivante le renvoie
//                 dans `before`.
//   time        : l'horodatage, en secondes Unix.
//   action      : e_armory_log_action (src/map/armory.hpp) ; `cause` le geste
//                 d'ensemble qui l'a portée (SET_TAKE, DEPOSIT_MANY…), 0 sinon.
//   piece_no, set_no, slot (255 : aucune place), detail, amount, amount_left :
//                 leur sens dépend de l'action, comme dans e_armory_log_action.
//   nameid … options : l'objet, de quoi le nommer ; 0 quand la ligne n'en a pas.
//   char_name   : le personnage qui a fait le geste, un du même compte
//                 Moonlight ; vide pour un geste du staff et les lignes qu'il
//                 cause.
//   set_name, set_name_was : 24 octets d'UTF-8 au plus, sans terminateur à 24.
// Le journal ne garde que des mouvements faits : un refus n'y entre pas.
struct PACKET_ZC_MOONLIGHT_ARMORY_log_entry {
	uint64 cursor;
	uint32 time;
	uint8 action;
	uint8 cause;
	uint32 piece_no;
	uint16 set_no;
	uint8 slot;
	int32 detail;
	uint16 amount;      ///< borné à 65 535
	uint16 amount_left; ///< borné à 65 535
	uint32 nameid;
	uint8 refine;
	uint8 enchantgrade;
	uint32 cards[4];
	struct ItemOptions options[5];
	char char_name[24];
	char set_name[24];
	char set_name_was[24];
} __attribute__((packed));

// ZC (server -> client): une page du journal, réponse à LOG. VARIABLE.
// Layout: [packetType:2][packetLength:2][count:2] puis count * ligne (148)
//   De la plus récente à la plus ancienne. Le verdict qui suit dit s'il en
//   reste (`remaining`). Rien d'un autre compte Moonlight ; ni identifiant
//   d'objet, ni compte, ni personnage autre que son nom.
struct PACKET_ZC_MOONLIGHT_ARMORY_LOG {
	int16 packetType;
	int16 packetLength;
	uint16 count;
	struct PACKET_ZC_MOONLIGHT_ARMORY_log_entry lines[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_LOG, 0x0f87);

// ── La collection de looks (commande LOOKS, ZC 0x0F84 et 0x0F85) ────────────
//
// Un LOOK est une apparence de costume : une coiffe ou une cape, et son
// sprite. Plusieurs objets du même sprite sont UN look ; un costume sans
// sprite est un look à lui seul. Un look acquis, ou débloqué, le reste au
// compte Moonlight. Ranger un costume n'ouvre aucun look, et aucun geste du
// staff non plus : seul LOOK_UNLOCK en ouvre un.
//
// 🔴 Le client n'envoie pas la commande LOOKS avant d'avoir lu
// MOONCLIENT_RULE_ARMORY_LOOKS, et le serveur n'envoie NI 0x0F84 NI 0x0F85 à
// une session qui ne l'a jamais envoyée : c'est la commande qui annonce que le
// client connaît la collection, jusqu'à sa déconnexion.
//
// La commande exige que la session tienne l'armurerie (NOT_OPEN sinon). Elle
// reçoit les 0x0F84, puis son verdict 0x0F80 dont `count` est le nombre de
// looks acquis. Refusée, elle ne reçoit que le verdict.
//
// `arg` vaut 0, ou MOONLIGHT_ARMORY_LOOKS_WARDROBE : le client lit aussi la
// GARDE-ROBE, et ne le pose qu'après MOONCLIENT_RULE_ARMORY_WARDROBE. La
// session le garde jusqu'à sa déconnexion : ses 0x0F84 portent les bits de
// la garde-robe, et l'état porté (0x0F88) suit les 0x0F84, avant le verdict.
// Tout autre bit, ou ce bit quand la garde-robe est fermée, rend FAIL.
#define MOONLIGHT_ARMORY_LOOKS_WARDROBE 0x01

enum e_moonlight_armory_look_flag : uint8 {
	MOONLIGHT_ARMORY_LOOK_ACQUIRED = 0x01, ///< le compte Moonlight l'a débloqué
	MOONLIGHT_ARMORY_LOOK_GARMENT  = 0x02, ///< une cape ; sinon une coiffe
	// Les bits qui suivent ne valent que pour une session qui a annoncé la
	// garde-robe ; ailleurs ils restent à 0.
	MOONLIGHT_ARMORY_LOOK_WEARABLE  = 0x04, ///< le personnage connecté peut le porter : un de ses costumes permet son job, à la demande de la collection
	MOONLIGHT_ARMORY_LOOK_PLACE_TOP = 0x08, ///< coiffe : il se porte à l'étage haut
	MOONLIGHT_ARMORY_LOOK_PLACE_MID = 0x10, ///< coiffe : il se porte à l'étage du milieu
	MOONLIGHT_ARMORY_LOOK_PLACE_LOW = 0x20, ///< coiffe : il se porte à l'étage du bas
};

// Un look de la collection. 7 octets.
//   nameid : l'objet qui REPRÉSENTE le look, le plus petit costume VENDU qui
//            porte son sprite : il donne le nom et l'icône, et c'est
//            lui que le 0x0F85 renvoie.
//   look   : le numéro de sprite de la coiffe ou de la cape ; 0 pour un
//            costume sans sprite, que le client montre par son icône.
//   flags  : e_moonlight_armory_look_flag.
struct PACKET_ZC_MOONLIGHT_ARMORY_look_entry {
	uint32 nameid;
	uint16 look;
	uint8 flags;
} __attribute__((packed));

// ZC (server -> client): un MORCEAU de la collection. VARIABLE.
// Layout: [packetType:2][packetLength:2][total:2][acquired:2][first:2][count:2]
//         puis count * look (7)
//   total    : le nombre de looks de la collection.
//   acquired : ceux que le compte Moonlight a ouverts.
//   first    : le rang, dans la collection, de la première entrée de la trame.
//   count    : les entrées de cette trame, par `nameid` croissant.
// Le client vide sa collection en recevant la trame dont `first` vaut 0 ; elle
// est complète quand `first + count == total`. 4 679 entrées au plus par
// trame de 32 767 octets.
struct PACKET_ZC_MOONLIGHT_ARMORY_LOOK_LIST {
	int16 packetType;
	int16 packetLength;
	uint16 total;
	uint16 acquired;
	uint16 first;
	uint16 count;
	struct PACKET_ZC_MOONLIGHT_ARMORY_look_entry looks[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_LOOK_LIST, 0x0f84);

// ZC (server -> client): une différence, les looks que la session vient
// d'APPRENDRE. VARIABLE.
// Layout: [packetType:2][packetLength:2][acquired:2][count:2] puis count * [nameid:4]
//   acquired : le nouveau nombre de looks acquis.
//   nameids  : le représentant de chaque look appris, tel que la liste le porte.
// Le seul geste qui ouvre un look est LOOK_UNLOCK : la trame part avant son
// verdict, après la différence de la pièce liée. Ailleurs, elle dit ce qu'une
// relecture de la collection a trouvé de neuf : un déblocage fait par un autre
// compte de jeu du compte Moonlight, ou une ligne posée par une opération sur
// la base. Elle part seule, ou avant le prochain verdict de l'armurerie (celui
// d'OPEN, qui relit sous le verrou). Le client l'applique tel quel.
struct PACKET_ZC_MOONLIGHT_ARMORY_LOOK {
	int16 packetType;
	int16 packetLength;
	uint16 acquired;
	uint16 count;
	uint32 nameids[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_LOOK, 0x0f85);

// ── La garde-robe (commandes LOOK_WEAR à LOOK_UNLOCK, ZC 0x0F88) ────────────
//
// Un personnage porte un look DÉBLOQUÉ à une place de costume, sans l'objet
// (src/map/armory_wardrobe.hpp). 🔴 Le client n'envoie ni les trois commandes
// ni le drapeau MOONLIGHT_ARMORY_LOOKS_WARDROBE avant d'avoir lu
// MOONCLIENT_RULE_ARMORY_WARDROBE, et le serveur n'envoie le 0x0F88 qu'à une
// session qui a annoncé la garde-robe par sa commande LOOKS.
//
// Les places : 0 coiffe basse, 2 cape, 8 coiffe haute, 9 coiffe du milieu,
// comme l'étage Costume des sets ; autre chose rend BAD_PLACE.
//
// Les trois commandes exigent la session qui tient l'armurerie (NOT_OPEN) ;
// une session qui n'a pas annoncé la garde-robe, ou une trame trop courte,
// rend FAIL sans rien faire. Elles ont la cadence de DEPOSIT.
//
// LOOK_WEAR (13 octets : [cmd][arg][nameid:4]) : `nameid` est un costume du
//   look, de préférence son représentant. Refus, dans l'ordre : UNAVAILABLE,
//   NO_ACCOUNT, NOT_OPEN, FAIL, BAD_PLACE (place), LOOK_NOT_IN_ALBUM,
//   LOOK_NOT_ACQUIRED (relu en base), BAD_PLACE (le look ne s'y porte pas :
//   sans sprite, cape à un étage, coiffe en cape, étage qu'aucun de ses
//   costumes ne permet), LOOK_JOB (aucun de ses costumes ne permet le job).
//   Porter efface le transmog du styliste de la place. Le 0x0F88 part, puis le
//   verdict : `piece_no` le représentant du look dès que `nameid` est d'un look
//   de l'album, 0 sinon ; `count` 1 si la place a changé, 0 si le même look y
//   était (le verdict seul).
// LOOK_REMOVE (9 octets) : les refus de LOOK_WEAR jusqu'à BAD_PLACE (place).
//   Le transmog n'est pas touché. `count` 1 si la place portait un look, puis
//   le 0x0F88 avant le verdict ; 0 sinon, le verdict seul.
// LOOK_UNLOCK (9 octets) : `arg` est le numéro d'une pièce RANGÉE. Refus, dans
//   l'ordre : UNAVAILABLE, NO_ACCOUNT, NOT_OPEN, FAIL, NO_PIECE, PIECE_AWAY,
//   LOOK_NOT_IN_ALBUM (ni costume de l'album), BOUND (déjà liée, au compte
//   compris), RENTAL, LOOK_ALREADY (rien n'est lié). D'une transaction, la
//   pièce se lie au compte (BOUND_ACCOUNT : elle ne s'échange, ne se vend, ne
//   se poste ni ne se jette plus, et n'entre pas au storage de guilde) et la
//   ligne du look naît. Partent un 0x0F7E de la pièce (`bindOnEquipType` 2),
//   un 0x0F85, puis le verdict : `piece_no` la pièce, `count` 1. Définitif.

// Une place de l'état porté. 10 octets.
//   place    : 0, 2, 8 ou 9.
//   nameid   : le représentant du look porté ; 0 si aucun.
//   transmog : la vue que le styliste pose à cette place ; 0 si aucune,
//              toujours 0 pour la cape. Un look et un transmog ne sont jamais
//              posés ensemble : le dernier geste l'emporte.
//   flags    : MOONLIGHT_ARMORY_WORN_HIDDEN_JOB.
struct PACKET_ZC_MOONLIGHT_ARMORY_worn_place {
	uint8 place;
	uint32 nameid;
	uint32 transmog;
	uint8 flags;
} __attribute__((packed));

// Le look est retenu mais ne se montre pas : le job ne le permet plus.
#define MOONLIGHT_ARMORY_WORN_HIDDEN_JOB 0x01

// ZC (server -> client): l'état porté ENTIER. VARIABLE.
// Layout: [packetType:2][packetLength:2][count:1] puis count * place (10)
//   Chaque place qui a un look ou un transmog, par place croissante ; une
//   place absente n'a ni l'un ni l'autre, et `count` 0 veut dire que rien
//   n'est porté. Le client remplace tout son état.
//   Il part dans la réponse au LOOKS qui annonce la garde-robe, après un
//   LOOK_WEAR ou un LOOK_REMOVE qui change une place, avant le verdict, et
//   seul quand l'état change hors des commandes : le styliste, un job qui
//   cache ou montre un look. Une carte sans costume et le réglage qui masque
//   les costumes cachent aussi un look, comme un costume : la trame ne le dit
//   pas.
struct PACKET_ZC_MOONLIGHT_ARMORY_LOOK_WORN {
	int16 packetType;
	int16 packetLength;
	uint8 count;
	struct PACKET_ZC_MOONLIGHT_ARMORY_worn_place places[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ARMORY_LOOK_WORN, 0x0f88);

// CZ (client -> server): ouvrir un storage, ou BASCULER vers un autre depuis les
// onglets du viewer. Fixe 5.
// Layout: [packetType:2][packetLength:2][stor_id:1]
//   stor_id : 0 = storage principal, 1..N = alternatif (conf/inter_server.yml).
//
// Ce que ce paquet apporte sur les @storagealt existants (src/custom/atcommand.inc) :
// ceux-ci FERMENT quand un storage est déjà ouvert (toggle) — basculer coûte donc
// deux commandes. Le handler ici enchaîne fermeture + ouverture, ce qu'un onglet
// doit faire en un clic. Les DROITS restent exactement ceux des commandes
// (pc_can_use_command sur "storage" / "storagealtN") : un onglet ne peut rien
// ouvrir que le joueur ne puisse déjà taper.
struct PACKET_CZ_MOONLIGHT_OPEN_STORAGE {
	int16 packetType;
	int16 packetLength;
	uint8 stor_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_OPEN_STORAGE, 0x0f1d);

// ZC (server -> client): storages accessibles à CE personnage + celui qui est ouvert.
// VARIABLE : [packetType:2][packetLength:2][cur_id:1][count:1]
//            puis count fois [stor_id:1][name:NAME_LENGTH]
//   cur_id : id du storage ouvert, 0xFF si aucun (liste poussée au login).
//   name   : nom du storage (inter_server.yml), NUL-paddé sur NAME_LENGTH.
// La liste est FILTRÉE par les droits du joueur — le client dessine ce qu'il
// reçoit, il ne connaît aucun nom ni aucun id à l'avance.
struct PACKET_ZC_MOONLIGHT_STORAGE_LIST {
	int16 packetType;
	int16 packetLength;
	uint8 cur_id;
	uint8 count;
	// suivi de count * [stor_id:1][name:NAME_LENGTH]
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_STORAGE_LIST, 0x0f1e);

// CZ (client -> server): fiche détaillée d'un monstre. Fixe 9.
// Layout: [packetType:2][packetLength:2][mob_id:4][by_view:1]
//   by_view = 1 quand l'id vient de ZC_MONSTER_INFO (skill Sense) : le client y
//   reçoit la classe de VUE (md->vd->look[LOOK_BASE]), pas l'id de mob_db — un
//   monstre déguisé (ViewClass) porte alors l'id d'un AUTRE monstre. Le serveur
//   fait la correspondance inverse, le client n'a pas mob_db.
//   by_view = 0 quand l'id vient déjà d'une source base-de-données (lien depuis
//   la table des drops d'un item, par exemple).
struct PACKET_CZ_MOONLIGHT_REQ_MOBINFO {
	int16  packetType;
	int16  packetLength;
	uint32 mob_id;
	uint8  by_view;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_REQ_MOBINFO, 0x0f1f);

// ZC (server -> client): fiche détaillée d'un monstre. VARIABLE.
//
// C'est le pendant « monstre » de ZC_MOONLIGHT_TECHDATA (fiche d'item) : tout ce
// que ZC_MONSTER_INFO (0x018C, skill Sense) NE transporte PAS — EXP, stats de
// base, ATK/MATK, modes, vitesse, drops, cartes de spawn, skills.
//
// Header fixe: [packetType:2][packetLength:2][mob_id:4][status:1]
//   status : 0 = ok, 1 = monstre inconnu (rien ne suit).
// Puis, si status == 0 :
//   [sprite_class:4]   classe de VUE -> c'est CELLE-CI qui charge le .spr/.act
//   [level:2][hp:4][sp:4]
//   [base_exp:4][job_exp:4][mvp_exp:4]
//   [atk_min:2][atk_max:2][matk_min:2][matk_max:2]
//   [def:2][def2:2][mdef:2][mdef2:2]
//   [str:2][agi:2][vit:2][int_:2][dex:2][luk:2]
//   [attack_range:2]
//   [size:1][race:1][element:1][element_lv:1][boss:1][class:1]
//
// ⚠ HIT / FLEE / CRIT ne sont VOLONTAIREMENT pas envoyés : mob_db ne les porte
// pas. Ce sont des dérivés que status_calc_misc() ne calcule qu'au SPAWN, sur
// un block_list ; l'entrée de mob_db les laisse à zéro. Les envoyer serait
// afficher des zéros crédibles — pire qu'une absence.
// Le CLIENT les recalcule à partir des champs ci-dessus, ce qui ne coûte rien :
// en pré-renewal (status.cpp, branche #else) HIT = niveau + DEX et
// FLEE = niveau + AGI, et le critique d'un monstre vaut TOUJOURS zéro puisque
// battle_config.enable_critical (= 17 = BL_PC|BL_MER) exclut BL_MOB — comme
// enable_perfect_flee (= 1 = BL_PC) exclut son esquive parfaite.
//
// ⚠ Retirés du paquet (et pas seulement de l'affichage) : les portées de VUE et
// de POURSUITE, le délai d'attaque et les deux durées d'animation. Ce sont des
// détails de moteur qui n'aidaient personne à décider s'il faut attaquer ou
// fuir. Le bloc fixe passe de 98 à 88 octets.
//   [mode:4]                            bitfield MD_* (agressif, assist, loot…)
//   [speed:2]                           temps de marche d'UNE case, en ms
//                                       (le client l'affiche en cases/seconde)
//   [resist:2 * 10]                     % encaissé par élément d'ATTAQUE 0..9,
//                                       SIGNÉ (le client peut afficher < 0, ce
//                                       que 0x018C ne permet pas : il borne à 0)
//   [namelen:1][name:namelen]           jname (nom affiché)
//   [drop_count:1] puis drop_count fois :
//       [nameid:4][rate:4][kind:1][namelen:1][name:namelen]
//       kind : 0 = drop normal, 1 = récompense MVP ; rate en 1/100 %
//   [spawn_count:1] puis spawn_count fois :
//       [qty:2][maplen:1][map:maplen]   nom d'index de carte (ex. « prt_fild08 »)
//   [skill_count:1] puis skill_count fois :
//       [skill_id:2][skill_lv:2][namelen:1][name:namelen]
//       name = skill_db `desc` (« Emotion »), à défaut l'AegisName
//       (« NPC_EMOTION »). 🔴 Il PART du serveur parce que le client ne sait
//       nommer que les compétences de JOUEUR : son wrapper Lua rend
//       « Unknown-Skill » sur toutes les `NPC_*`, soit l'essentiel de
//       l'arsenal d'un monstre. Le client préfère son propre nom quand il en
//       a un (localisé) et retombe sur celui-ci sinon.
//       Dédupliqué sur (id, niveau) : mob_skill_db porte une LIGNE par état
//       d'IA et par condition, pas une par compétence.
//   [aegislen:1][aegis:aegislen]        AegisName, l'identité UNIQUE du monstre
//   [summoned:1][namesake_count:1][namesake_ref:4]
//   [est_base_exp:4][est_job_exp:4]     ce que CE monstre rapporte à CE joueur
//   [next_base_exp:4][next_job_exp:4]   les deux paliers du niveau suivant
//   [exp_flags:1]                       bit0 = niveau de base MAX, bit1 = job MAX
//
// ⚠ Le bloc d'EXP estimée est le SEUL contenu de ce paquet qui dépende du joueur
// qui regarde : mob_estimate_exp_gain y applique le malus de haut niveau et les
// bonus personnels (bExpAddRace / bExpAddClass, Battle Manual, VIP, event EXP),
// exactement comme le fait la warp agent en script via getmonsterexprate. C'est
// un INSTANTANÉ — il vieillit dès que le joueur change de niveau ou de buff, et
// c'est au client de redemander la fiche à ce moment-là.
// Les paliers partent avec pour que le client exprime le gain en pour cent de la
// barre sans dépendre de globales qu'il devrait tenir à jour lui-même. Au niveau
// maximum, `next_*` vaut le plafond de STOCKAGE de l'EXP et non un palier à
// franchir : d'où `exp_flags`, qui le dit plutôt que de laisser deviner.
//
// Les trois listes sont bornées (uint8 de comptage) ; le serveur tronque et le
// client le signale. Tout est envoyé à la volée en WFIFO, packetLength en dernier.
struct PACKET_ZC_MOONLIGHT_MOBINFO {
	int16  packetType;
	int16  packetLength;
	uint32 mob_id;
	uint8  status;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_MOBINFO, 0x0f20);

// ZC (server -> client): canaux de chat visibles par CE personnage.
// VARIABLE : [packetType:2][packetLength:2][count:1]
//            puis count fois [flags:1][color:4][name:CHAN_NAME_LENGTH][alias:CHAN_NAME_LENGTH]
//   flags : bit0 = le canal n'existe que si le joueur est en guilde (#ally),
//           bit1 = le joueur a le droit d'y écrire (CHAN_OPT_CAN_CHAT).
//   color : couleur du canal telle que le serveur la STOCKE, c'est-à-dire en
//           BGR (channel.cpp, read_config : « RGB to BGR » à la lecture de
//           channels.conf). Le client refait la conversion, il ne devine rien.
//   name  : SANS le '#' — c'est ainsi que `struct Channel` le range, et
//           `channel_name2channel` compare toujours sur `chname + 1`.
//   alias : libellé d'affichage (« [Global] »), tel qu'écrit dans channels.conf.
//
// Pourquoi ce paquet. Le client offre les canaux du serveur dans la
// combo de la barre de chat ; il n'a aucun moyen de les CONNAÎTRE — ils vivent
// dans conf/channels.conf, filtrés par groupid, et la seule façon de les lire
// en jeu est de taper « @channel list » et d'en analyser le texte, qui est
// localisé (msg_txt 1409/1410) donc instable. Même raison, même patron que
// ZC_MOONLIGHT_STORAGE_LIST : le serveur possède la liste et ses droits, le
// client dessine ce qu'il reçoit.
//
// La liste part au login. Elle n'a pas à être renvoyée ensuite : le nom des
// canaux de MAP et d'ALLIANCE est celui du gabarit (`#map`, `#ally`), le même
// sur toutes les cartes et pour toutes les guildes — seule leur EXISTENCE varie,
// et pour l'alliance c'est le bit0 qui le dit, le client sachant déjà s'il est en
// guilde.
struct PACKET_ZC_MOONLIGHT_CHANNEL_LIST {
	int16 packetType;
	int16 packetLength;
	uint8 count;
	// suivi de count * [flags:1][color:4][name:CHAN_NAME_LENGTH][alias:CHAN_NAME_LENGTH]
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_CHANNEL_LIST, 0x0f21);

// CZ (client -> server): propriétés SERVEUR d'une entité du monde. Fixe 8.
// Layout: [packetType:2][packetLength:2][gid:4]
//
// `gid` est l'identifiant que le CLIENT voit — celui de son quad de picking.
// Pour un joueur c'est l'account_id, pour tout le reste l'id d'objet : dans les
// deux cas exactement la clé de map_id2bl(), donc rien à convertir.
//
// 🔴 RÉSERVÉ AU STAFF. La réponse décrit des choses qu'un joueur n'a pas à
// connaître (fichier de script d'un NPC, id de spawn d'un mob, char_id d'un
// autre joueur). Le gate est SERVEUR — niveau de groupe >= 80 — et pas
// seulement l'absence de bouton côté client.
struct PACKET_CZ_MOONLIGHT_REQ_ENTITY_PROPS {
	int16  packetType;
	int16  packetLength;
	uint32 gid;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_REQ_ENTITY_PROPS, 0x0f22);

// ZC (server -> client): propriétés SERVEUR d'une entité. VARIABLE.
//
// Header fixe: [packetType:2][packetLength:2][gid:4][status:1][count:1]
//   status : 0 = ok, 1 = aucune entité pour ce gid, 2 = refusé (pas staff).
// Puis count fois : [key_len:1][key:N][val_len:1][val:M]
//
// ⚠ Le type d'entité ne voyage PAS en champ binaire : `bl_type` est un MASQUE
// (BL_CHAT = 0x100, BL_ELEM = 0x200) qui ne tient pas dans un octet, et un
// second champ que personne ne lit ne vaut pas une largeur de plus. Le type part
// en clair, comme première propriété de la section « Serveur » — c'est de toute
// façon sous cette forme qu'il se lit.
//
// 🔴 Le corps est une LISTE CLÉ/VALEUR, pas une structure. Ce n'est pas de la
// paresse : un inspecteur n'a pas de schéma, il décrit ce qu'il trouve, et ce
// qu'il trouve dépend du type de l'entité — un NPC de warp, un mob invoqué et
// une unité de compétence n'ont pas trois champs en commun. Une structure rigide
// aurait imposé un champ « libre » de toute façon, et surtout : ajouter une
// propriété deviendrait une rupture de protocole à déployer des deux côtés,
// alors qu'ici le serveur seul suffit.
//
// Convention : une paire dont la VALEUR est vide est un TITRE DE SECTION. Le
// client la dessine en séparateur. C'est ce qui remplace un découpage en groupes
// dans le paquet lui-même.
//
// Les clés et les valeurs sont écrites par le SERVEUR et affichées telles
// quelles : elles ne passent par aucun catalogue de traduction, comme les
// messages serveur relayés par le chat.
struct PACKET_ZC_MOONLIGHT_ENTITY_PROPS {
	int16 packetType;
	int16 packetLength;
	uint32 gid;
	uint8 status;
	uint8 count;
	// suivi de count * [key_len:1][key][val_len:1][val]
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ENTITY_PROPS, 0x0f23);

// CZ (client -> server): ce que l'interface moderne de ce client SAIT AFFICHER.
// Layout: [packetType:2][packetLength:2][caps:4], masque `e_moonlight_ui_cap`.
//
// 🔴 À quoi ça sert, et pourquoi `client_verified` ne suffit pas. Le handshake
// d'intégrité dit « c'est un client » ; il ne dit pas laquelle de ses
// interfaces est ALLUMÉE — elles sont toutes opt-in, et le joueur peut en
// éteindre une au milieu d'une conversation. Or les balises maison (`<MOBL>`,
// `<CRAF>`, `<IMG>`…) ne sont rendues que par ces interfaces-là : envoyées à un
// joueur resté sur le dialogue natif, elles s'afficheraient en toutes lettres.
// C'est ce masque qui permet à `clif_scriptmes` de dégrader plutôt que de parier.
//
// Déclaré VARIABLE dans clif_packetdb.hpp (longueur lue du flux, handler qui
// vérifie ce qu'il a reçu) : un champ pourra s'ajouter sans que les deux côtés
// aient à être déployés dans la même seconde.
struct PACKET_CZ_MOONLIGHT_UI_CAPS {
	int16  packetType;
	int16  packetLength;
	uint32 caps;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_UI_CAPS, 0x0f24);

// CZ (client -> server): outillage NPC du menu contextuel (client :
// EntityContextMenu, section staff). Layout: [packetType:2][packetLength:2]
// [gid:4][action:1], `action` = `e_moonclient_npc_admin_action`.
//
// 🔴 On désigne le NPC par son GID, PAS par son nom. `@unloadnpc`, `@npcmove` et
// consorts passent par `npc_name2id`, dont la clé est `exname` — le nom UNIQUE.
// Le client, lui, ne connaît que le nom AFFICHÉ (celui de la plaque, `nd->name`),
// et les deux diffèrent dès qu'il y a un duplicate ou un `#suffixe`. Rejouer une
// commande @ depuis le client aurait donc raté précisément les NPC dupliqués, en
// silence, avec « This NPC doesn't exist ». Le GID, lui, est ce que le client a
// sous le curseur et ce que `map_id2nd` prend directement.
//
// Corollaire : « recharger » n'était même pas exprimable côté client. Ce qui se
// recharge, c'est le FICHIER (`@reloadnpcfile <path>`), et le chemin ne vit que
// dans `nd->path`, côté serveur.
//
// 🔴 Gate SERVEUR : niveau de groupe >= 99. Plus haut que l'inspecteur (>= 80)
// parce qu'ici on n'affiche pas, on MODIFIE l'état du serveur pour tout le monde
// — décharger un NPC le retire à tous les joueurs connectés.
//
// Pas de ZC en retour : le compte rendu part en `clif_displaymessage`, comme
// celui d'un atcommand, et s'affiche dans le chat sans rien de plus à écrire des
// deux côtés.
struct PACKET_CZ_MOONLIGHT_NPC_ADMIN {
	int16  packetType;
	int16  packetLength;
	uint32 gid;
	uint8  action;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_NPC_ADMIN, 0x0f25);

// Miroir exact des `kNpcAdmin*` côté client
// (src/features/windows/entity_context_menu.cc) : les deux listes bougent
// ensemble, et les valeurs ne se réordonnent pas.
enum e_moonclient_npc_admin_action : uint8 {
	MOONCLIENT_NPC_ADMIN_RELOAD_FILE = 0,  // recharger le fichier de script d'où il vient
	MOONCLIENT_NPC_ADMIN_UNLOAD      = 1,  // décharger ce NPC et ses duplicates
	MOONCLIENT_NPC_ADMIN_MOVE_TO_ME  = 2,  // le poser sur la case du demandeur
};

// ── Outillage JOUEUR du menu contextuel (staff) ──────────────────────────────
//
// CZ (client -> server) : ce que faisait le NPC `#gmclicdroit`, porté dans le
// sous-menu « Outils du staff » du menu contextuel (client :
// EntityContextMenu). Layout : [packetType:2][packetLength:2][aid:4][action:1]
// [param:4], `action` = `e_moonclient_player_admin_action`.
//
// 🔴 Le serveur RÉSOUT le nom lui-même puis rejoue l'atcommand correspondante
// par `is_atcommand(..., type 1)`, exactement comme si le staff l'avait tapée.
// C'est ce qui fait que la permission de groupe reste la SEULE autorité : un
// « Event Manager » sans `block:` dans conf/groups.yml se voit refuser « Bannir »
// même si le bouton s'affiche, et le compte rendu (réussite comme refus) part
// dans le chat par le canal habituel. Refaire les contrôles ici aurait créé une
// seconde table de droits qui aurait dérivé de la première.
//
// 🔴 Le client envoie l'AID, pas le nom. C'est ce qu'il a sous le curseur, et
// c'est ce que `map_id2sd` prend directement — un nom recopié depuis la plaque
// aurait pu être tronqué, ou désigner un homonyme d'une autre carte.
//
// Gate SERVEUR : niveau de groupe >= 80, le même que l'inspecteur — le seuil fin
// est celui de chaque atcommand. Pas de ZC en retour : tout revient par
// `clif_displaymessage`.
struct PACKET_CZ_MOONLIGHT_PLAYER_ADMIN {
	int16  packetType;
	int16  packetLength;
	uint32 aid;
	uint8  action;
	int32  param;    // MOONCLIENT_PLAYER_ADMIN_EVENT_POINTS : le delta, signé
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_PLAYER_ADMIN, 0x0f2b);

// Miroir exact des `kPlayerAdmin*` côté client
// (src/features/windows/entity_context_menu.cc) : les deux listes bougent
// ensemble, et les valeurs ne se réordonnent pas.
//
// ⚠ « Muet » et « rendre la parole » sont DEUX actions, pas une bascule. Le
// client ne sait pas si la cible porte SC_NOCHAT, et un joueur muet reste dans le
// monde, à côté de celui qui clique : une bascule aurait rendu la parole à qui
// venait d'être puni par un autre membre du staff. `@mute 60` n'est d'ailleurs
// pas l'inverse d'`@unmute` — elle AJOUTE 60 minutes au compteur de manières.
//
// 🔴 La PRISON, elle, est bien UNE seule action. Deux raisons, et la seconde est
// la vraie : `pc_jail` téléporte sur `MAP_JAIL`, donc un joueur emprisonné n'est
// visible QUE depuis la prison — or on ne peut cliquer droit que sur ce qu'on a à
// l'écran. Dans le monde, la cible n'est jamais emprisonnée ; dans `sec_pri`,
// elle l'est toujours. Les deux sens ne sont jamais disponibles en même temps, et
// une entrée sur deux aurait toujours été morte. (`@jail` et `@unjail` refusent
// de toute façon poliment quand l'état est déjà celui qu'elles produiraient.)
enum e_moonclient_player_admin_action : uint8 {
	MOONCLIENT_PLAYER_ADMIN_COME_HERE    = 0,  // le faire marcher jusqu'à nous
	MOONCLIENT_PLAYER_ADMIN_SIT_STAND    = 1,  // @sitstand (bascule)
	MOONCLIENT_PLAYER_ADMIN_EVENT_POINTS = 2,  // param = delta de points d'event
	MOONCLIENT_PLAYER_ADMIN_MUTE         = 3,  // @mute 60
	MOONCLIENT_PLAYER_ADMIN_UNMUTE       = 4,  // @unmute
	MOONCLIENT_PLAYER_ADMIN_JAIL_TOGGLE  = 5,  // @jail / @unjail selon SC_JAILED
	MOONCLIENT_PLAYER_ADMIN_NUKE         = 6,  // @nuke
	MOONCLIENT_PLAYER_ADMIN_BLOCK        = 7,  // @block : bannit le COMPTE
	MOONCLIENT_PLAYER_ADMIN_CLIENT_INFO  = 8,  // @client : client et patch
};

// ⚠ Pas d'action « expulser » ici, et ce n'est pas un oubli : le menu natif
// du client en a déjà une (code 28 -> CZ_GM_KICK 0x00cc), et `clif_parse_GMKick`
// rejoue exactement le même `@kick <nom>` avec les mêmes droits. Le client la
// rejoue donc plutôt que d'ouvrir un second chemin vers la même commande.

// Bornes du don de points d'event, reprises telles quelles du NPC `#gmclicdroit`
// qu'il remplace : au plus 50 dans un sens ou dans l'autre par geste. Le client
// borne sa saisie, le serveur reborne — c'est lui qui décide.
#define MOONCLIENT_PLAYER_ADMIN_POINTS_STEP 50

// ── Couleurs de corps choisies par le joueur ────────────────────────────────
//
// 🔴 Ce qui circule n'est PAS une palette : c'est une RECETTE, huit réglages HSV
// appliqués aux « rampes » (les dégradés) de la palette interne du sprite. Le
// serveur ne l'interprète jamais — il la stocke telle quelle et la rediffuse.
// C'est ce qui la fait tenir en 40 octets au lieu du kilo-octet d'une palette,
// et c'est aussi ce qui interdit d'y toucher : seuls les clients savent la
// traduire en couleurs, et ils doivent tous la traduire IDENTIQUEMENT.
//
// Un RÉGLAGE de rampe fait 5 octets :
//     [teinte:int16 LE][saturation:int8][luminosité:int8][absolu:uint8]
// Il y en a exactement MOONCLIENT_STYLE_RAMPS, et ce nombre fait partie du
// format : le changer OBLIGE à incrémenter MOONCLIENT_STYLE_WIRE_VERSION.
//
// Miroir exact de src/features/fx/style_sync.h côté client.
#define MOONCLIENT_STYLE_RAMPS        8
#define MOONCLIENT_STYLE_ADJUST_BYTES (MOONCLIENT_STYLE_RAMPS * 5)  // 40
// 🔴 Miroir de `fx::style_sync::kWireVersion`. Les deux bougent ensemble.
//
// Une SEULE version est acceptée : les autres se jettent, et le joueur retrouve
// son apparence native. Cet octet n'est pas là pour migrer, mais parce que le
// client et le serveur ne sont jamais déployés à la même seconde — pendant un
// patch, des clients d'hier et d'aujourd'hui se croisent sur la même carte.
//
// ⚠ Le serveur ne LIT pas ces octets, il les relaie ; c'est justement pour ça
// qu'il doit filtrer ICI. Le client destinataire n'a aucun moyen de savoir de
// quelle époque vient la recette qu'on lui envoie.
//
// v6 (2026-08-12) : classement des rampes pondéré par la saturation côté client.
// Pas un octet ne bouge dans la trame — c'est le SENS des rangs qui change, une
// recette ne désignant ses pièces que par un rang. Les cinq versions
// précédentes (2026-08-11/12) ajoutaient des champs et se migraient ; celle-ci
// se jette, comme la v2 qui avait déjà déplacé les frontières de rampes.
//
// 🔴 Elle est la SEULE entrée que le serveur interprète. Tout le reste, il le
// range sans le comprendre ; celle-ci, il l'APPLIQUE par `pc_changelook`, ce qui
// l'écrit dans `sd->status.hair`, la sauvegarde avec le personnage et l'annonce
// à la zone par le ZC_SPRITE_CHANGE natif — clients vanilla compris. Elle est
// dans la recette parce que POUR LE JOUEUR la coiffure fait partie du style.
// v7 (2026-08-15) : une recette PAR CORPS. La trame gagne quatre octets de clé,
// et un joueur peut avoir plusieurs entrées dans le même lot.
//
// 🔴 Le fait marquant, pour ce fichier : le serveur ne SAIT PAS ce que cette clé
// désigne, et n'a pas à le savoir. C'est le condensé du chemin de sprite du
// corps, calculé par le client — la seule machine qui résolve ce chemin, avec
// tous ses cas particuliers (montures, styles de corps, costumes). Le serveur
// range N recettes sous leurs clés, les rediffuse toutes, et laisse chaque
// client destinataire choisir celle qui correspond au corps qu'il voit.
//
// Les recettes v6 sont donc jetées : ne portant aucune clé, rien ne dirait à
// quel corps les rattacher.
#define MOONCLIENT_STYLE_WIRE_VERSION 7

// Nombre de corps qu'un personnage peut habiller séparément.
//
// 🔴 Ce plafond dimensionne le STOCKAGE : une variable de personnage par
// variante (cf. MOONCLIENT_STYLE_VARS dans clif.cpp), chacune tenant très
// largement sous les 254 caractères d'une `char_reg_str`. Le monter demande donc
// d'ajouter des variables, pas seulement de changer ce nombre. Miroir de
// `fx::style_sync::kMaxVariants`.
#define MOONCLIENT_STYLE_MAX_VARIANTS 4

// Drapeaux d'une entrée de recette.
enum e_moonclient_style_flag : uint8 {
	// CZ : efface la variante de CE corps. ZC : ce joueur n'a plus rien du tout.
	MOONCLIENT_STYLE_CLEAR = 0x01,
	// CZ seulement : efface TOUTES les variantes du personnage.
	MOONCLIENT_STYLE_CLEAR_ALL = 0x02,
	// ZC : cette variante est celle du REPLI, appliquée par le client aux corps
	// qui n'ont pas la leur. 🔴 C'est le serveur qui la désigne — s'il laissait
	// chaque client la deviner, deux clients pourraient en choisir des
	// différentes selon l'ordre d'arrivée des paquets.
	// CZ : le joueur demande que CE corps devienne son style principal, donc le
	// repli ; le serveur range sa variante en tête.
	MOONCLIENT_STYLE_DEFAULT = 0x04,
};

// CZ (client -> server): le joueur partage le style d'UN de ses corps. Fixe 56.
// Layout: [packetType:2][packetLength:2][version:1][flags:1][body_key:4]
//         [palette_id:2][hair_palette_id:2][hair_style:2][adjusts:40]
//   body_key        : condensé du sprite de corps. OPAQUE ici. 0 = refusé.
//   palette_id      : palette de vêtement officielle 1..553, -1 = d'origine.
//   hair_palette_id : palette de cheveux officielle 1..251, -1 = d'origine.
//   hair_style      : coiffure 1..80, -1 = celle du personnage. 🔴 APPLIQUÉE.
//   Les bornes sont celles de battle_conf (min/max_cloth_color, min/max_hair_color,
//   min/max_hair_style) : une trame qui en sort est jetée.
struct PACKET_CZ_MOONLIGHT_STYLE {
	int16 packetType;
	int16 packetLength;
	uint8 version;
	uint8 flags;
	uint32 body_key;
	int16 palette_id;
	int16 hair_palette_id;
	int16 hair_style;
	uint8 adjusts[MOONCLIENT_STYLE_ADJUST_BYTES];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_STYLE, 0x0f26);

// Une entrée du lot ZC : 56 octets. UNE PAR VARIANTE — un joueur qui a habillé
// son corps et sa monture en occupe deux, avec le même `gid`.
//
// ⚠ `hair_style` y figure mais n'est PAS à poser sur l'acteur : le serveur l'a
// déjà appliquée et son ZC_SPRITE_CHANGE natif est parti avant. Elle sert à ce
// que l'écho renvoyé au propriétaire porte une allure complète.
struct PACKET_MOONCLIENT_STYLE_ENTRY {
	uint32 gid;
	uint8  version;
	uint8  flags;
	uint32 body_key;
	int16  palette_id;
	int16  hair_palette_id;
	int16  hair_style;
	uint8  adjusts[MOONCLIENT_STYLE_ADJUST_BYTES];
} __attribute__((packed));

// ZC (server -> client): les recettes des joueurs en vue. VARIABLE.
// Layout: [packetType:2][packetLength:2][count:2] puis count × 56 octets.
//
// 🔴 Un lot REDÉFINIT INTÉGRALEMENT les variantes des joueurs qu'il mentionne :
// le client vide ce qu'il sait d'un GID à la première entrée qui le concerne.
// Le serveur doit donc TOUJOURS envoyer l'ensemble complet d'un personnage, même
// quand une seule de ses variantes vient de changer.
//
// Le LOT existe parce qu'arriver sur une carte peuplée fait entrer des dizaines
// de joueurs d'un coup. En pratique la diffusion au spawn n'en envoie qu'un à la
// fois (un joueur entre dans la vue d'un autre) ; le format n'impose donc rien,
// mais il n'interdit pas non plus de grouper plus tard.
struct PACKET_ZC_MOONLIGHT_STYLES {
	int16 packetType;
	int16 packetLength;
	int16 count;
	// suivi de count × PACKET_MOONCLIENT_STYLE_ENTRY.
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_STYLES, 0x0f27);

// ZC (server -> client): un NPC pilote la fenêtre de couleurs du joueur. Fixe 5.
// Layout: [packetType:2][packetLength:2][mode:1]
//   mode : 0 = fermer, 1 = ouvrir, 2 = basculer.
//
// 🔴 « Ouvrir » et « basculer » sont DEUX commandes distinctes, et c'est
// délibéré : un styliste qui dirait « bascule » refermerait la fenêtre que le
// joueur venait d'ouvrir lui-même par son raccourci.
struct PACKET_ZC_MOONLIGHT_STYLE_OPEN {
	int16 packetType;
	int16 packetLength;
	uint8 mode;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_STYLE_OPEN, 0x0f28);

// ── [Stingor] Fenêtre de CIBLE (CZ 0x0F29 -> ZC 0x0F2A) ──────────────────────
//
// Le client connaît déjà le nom, la race et l'élément d'un monstre : le serveur
// les lui écrit dans la plaque de nom (guild_name = race, position_name =
// élément, party_name = « Lv. X | HP: Y% », cf. clif_name). Ce qu'il ne connaît
// d'AUCUNE entité tierce, c'est le **SP** : aucun paquet du protocole ne le
// transporte, et la barre du bas de UIMonsterGage reste donc à zéro côté client.
// C'est ce trou-là que ce couple comble, avec les HP exacts en prime.
//
// Le client DEMANDE (il n'y a pas d'abonnement côté serveur) : tant que sa
// fenêtre de cible est ouverte il réémet la requête à cadence lente. Aucun état
// n'est gardé ici : pas de timer à nettoyer, pas de fuite à la déconnexion, et
// une fenêtre fermée ne coûte rien.
//
// 🔴 GATE PVP. Les PV EXACTS et le SP ne partent que pour soi, son groupe, sa
// guilde, ses propres compagnons, et un monstre dont le jeu montre déjà les PV
// exacts au demandeur. Pour tout le reste, les PV partent en POURCENTAGE (bit
// 16 de `known`). Une cible cachée que le demandeur ne verrait pas en jeu
// répond statut 1, comme une cible hors de vue.
struct PACKET_CZ_MOONLIGHT_TARGET_INFO {
	int16  packetType;
	int16  packetLength;
	uint32 gid;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_TARGET_INFO, 0x0f29);

// ZC (server -> client): l'état de l'entité ciblée. Bloc FIXE.
//
//   status : 0 = ok, 1 = hors de portée ou inexistante (la fenêtre se ferme).
//   known  : masque de ce qui est RENSEIGNÉ — 1 = HP, 2 = SP, 4 = niveau,
//            8 = race/élément/taille, 16 = PV en POURCENTAGE (avec le bit 1 :
//            hp sur 0..100 et maxhp = 100). Un champ dont le bit est à 0 est à ignorer :
//            « 0 PV » et « PV inconnus » ne se ressemblent pas à l'écran.
//   type   : e_moonclient_target_type (PC/MOB/NPC/HOM/MER/PET/ELEM), pas le masque
//            bl_type qui ne tient pas dans un octet.
struct PACKET_ZC_MOONLIGHT_TARGET_INFO {
	int16  packetType;
	int16  packetLength;
	uint32 gid;
	uint8  status;
	uint8  known;
	uint8  type;
	int16  level;
	uint32 hp;
	uint32 maxhp;
	uint32 sp;
	uint32 maxsp;
	uint8  race;
	uint8  element;
	uint8  element_lv;
	uint8  size;
	uint8  boss;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_TARGET_INFO, 0x0f2a);
// [Stingor] MVP tracker (CZ 0x0F30, ZC 0x0F31, ZC 0x0F32).
//
// 🔴 0x0F2B..0x0F2F étaient DÉJÀ pris (PLAYER_ADMIN, REQ_STATUS_LIST /
// STATUS_LIST, REQ_LOOKS / LOOKS) alors qu'un registre côté client annonçait
// encore 0x0F2B. La table de ce fichier fait foi.
//
// Trois opcodes, pas douze : même patron que CZ_MOONLIGHT_PRESET_CMD, qui porte
// toutes les commandes de presets dans un seul paquet variable.
//
// CZ : toutes les commandes du carnet de chasse.
// Layout: [type:2][len:2][cmd:1][a:4][b:4][text: len-13 octets, NON terminé]
//   cmd 1  = SNAPSHOT     : demande catalogue + instantané + favoris + groupe
//   cmd 2  = CREATE       : text = nom du groupe (au-delà de 31 octets :
//                          refusé)
//   cmd 3  = DISSOLVE
//   cmd 4  = INVITE       : text = nom de personnage
//   cmd 5  = ACCEPT
//   cmd 6  = DECLINE
//   cmd 7  = LEAVE
//   cmd 8  = KICK         : text = nom de personnage
//   cmd 9  = FAVORITE     : a = slot_id, b = 0 retirer / 1 ajouter
//   cmd 10 = MANUAL       : a = slot_id, b = heure de mort UNIX (0 = maintenant)
// `a` et `b` sont toujours présents, même inutilisés : le décodage ne dépend
// jamais de la commande, seule leur INTERPRÉTATION en dépend.
//
// Suffixe facultatif, l'IDENTIFIANT DE COMMANDE :
//   [texte : n octets, sans NUL][0x00][request_id:4]   (len = 13 + n + 5)
// Il se reconnaît à son NUL, qu'un texte sans suffixe ne porte jamais (copié sur
// strlen() octets). Le résultat (ZC 0x0F32 kind 2) le rend alors en queue.
struct PACKET_CZ_MOONLIGHT_MVP_CMD {
	int16  packetType;
	int16  packetLength;
	uint8  cmd;
	uint32 a;
	uint32 b;
	char   text[1];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_MVP_CMD, 0x0f30);

// ZC : le catalogue, l'instantané, un delta, les favoris. Distingués par `kind`.
// Layout: [type:2][len:2][kind:1][server_time:8][count:2] puis count entrées
//   kind 0 CATALOGUE : [slot_id:2][mob_id:2][slot_kind:1][delay1:4][delay2:4]
//                      [map:MAP_NAME_LENGTH_EXT][name:NAME_LENGTH]
//   kind 1 INSTANTANÉ / kind 2 DELTA :
//                      [slot_id:2][source:1][mob_id:2][kill_time:8][exact:8]
//                      [tomb_x:2][tomb_y:2][by_user_id:4][reported_at:8]
//   kind 3 FAVORIS   : [slot_id:2]
//
// `server_time` voyage dans CHAQUE paquet : le client en tire un décalage une
// fois pour toutes et n'a plus jamais besoin d'un fuseau. Le prototype PHP s'est
// fait piéger exactement là.
// `exact = 0` veut dire « non mérité » : le client dessine alors une FENÊTRE
// déduite de delay1/delay2, jamais un point.
// `tomb_x = -1` veut dire « position inconnue ». 0,0 est une cellule VALIDE :
// les confondre reproduirait le bug du Convex Mirror natif.
struct PACKET_ZC_MOONLIGHT_MVP_STATE {
	int16  packetType;
	int16  packetLength;
	uint8  kind;
	int64  server_time;
	uint16 count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_MVP_STATE, 0x0f31);

// ZC : le groupe, une invitation en attente, ou le refus d'une commande.
// Layout: [type:2][len:2][kind:1][result:1][group_id:4][owner_user_id:4]
//         [name:MVP_GROUP_NAME_LEN][count:1] puis count fois
//         [user_id:4][level:2][online:1][char_name:NAME_LENGTH]
//   kind 0 GROUPE     : group_id = 0 signifie « dans aucun groupe »
//   kind 1 INVITATION : group_id + name de l'invitant, count = 0
//   kind 2 RÉSULTAT   : result = e_mvp_group_result, le reste est vide. Les codes
// Les noms de personnage ne sont PAS stockés (ils mentiraient au premier
// renommage) : ils sont recalculés ici, comme le fait pc_ignorechat_load.
//
// QUEUES, après la dernière entrée. Aucune ne part à un client qui ne l'a pas
// demandée : la structure ci-dessous ne bouge pas.
//   kind 0 : [self_user_id:4]
//   kind 1 : [origin:1]
//            (e_mvp_invite_origin ; jamais sur l'invitation de la poignée de
//            main, qui part avant l'annonce des capacités)
//   kind 2 : [request_id:4][cmd:1]     si la commande portait un identifiant
// Un lecteur lit par longueur et ignore l'excédent : une queue future s'ajoute
// APRÈS celles-ci. ⚠ Un `kind` neuf se lit comme un groupe chez un client qui ne
// le connaît pas : tout ce qui n'est ni 1 ni 2.
struct PACKET_ZC_MOONLIGHT_MVP_GROUP {
	int16  packetType;
	int16  packetLength;
	uint8  kind;
	uint8  result;
	uint32 group_id;
	uint32 owner_user_id;
	char   name[32];
	uint8  count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_MVP_GROUP, 0x0f32);
// ── [Stingor] Qui est HORS du partage d'EXP, dans le groupe (ZC 0x0F35) ─────
//
// POURQUOI CE PAQUET EXISTE. `party_exp_share` écarte silencieusement des
// membres du partage : un joueur inactif depuis `idle_no_share` secondes, un
// mort, un vendeur. Écarté, il ne reçoit AUCUN appel à `pc_gainexp` — donc pas
// d'EXP, et pas davantage la ligne de `@showexp`, qui n'est émise qu'au bout de
// ce chemin. Rien, nulle part, ne le lui disait : le joueur constatait seulement
// que « le partage à parts égales ne marche pas » (rapport de bug du 2026-09-07).
//
// 🔴 LE CLIENT NE PEUT PAS LE DÉDUIRE. `sd->idletime` n'est écrit que par les
// handlers de paquets du map-server, et `battle_config.idletime_option` décide
// de ce qui compte comme une activité : un client ne voit rien de ce que font
// les autres, et ne connaît pas non plus le seuil configuré. D'où l'unique champ
// d'en-tête, `idle_secs` — la valeur EFFECTIVE de `battle_config.idle_no_share`,
// pour que l'interface puisse écrire « inactif depuis plus de 15 s » sans
// recopier un 15 qui vit dans conf/import/battle_conf.txt.
//
// 🔴 LA CARTE N'EST PAS DEDANS, ET C'EST VOULU. `party_exp_share` compare la
// carte de chaque membre à celle du MONSTRE : cette condition-là n'a de sens que
// face à un kill donné, que le serveur ne peut pas anticiper. Le client, lui,
// porte déjà la carte de chaque membre dans sa liste de groupe et la compare à
// la sienne. Chacun dit ce qu'il sait ; personne ne devine.
//
// Poussé par `party_send_xy_timer`, et UNIQUEMENT quand l'état change : un
// groupe dont tout le monde tape n'émet rien du tout.
//
// Layout: [type:2][len:2][idle_secs:2][count:2] puis count × MOONCLIENT_PARTY_SHARE_ENTRY
enum e_moonclient_party_share : uint8 {
	MOONCLIENT_PSHARE_OK   = 0x00,  ///< reçoit bien sa part
	MOONCLIENT_PSHARE_IDLE = 0x01,  ///< inactif depuis >= idle_no_share secondes
	MOONCLIENT_PSHARE_DEAD = 0x02,  ///< mort
	MOONCLIENT_PSHARE_BUSY = 0x04,  ///< salon de discussion, échoppe ou achat automatique
};

struct MOONCLIENT_PARTY_SHARE_ENTRY {
	uint32 aid;    ///< account_id : la clé des lignes de groupe, côté client
	uint8  flags;  ///< e_moonclient_party_share ; 0 = ce membre reçoit sa part
} __attribute__((packed));

struct PACKET_ZC_MOONLIGHT_PARTY_SHARE {
	int16  packetType;
	int16  packetLength;
	uint16 idle_secs;  ///< battle_config.idle_no_share ; 0 = la règle est ÉTEINTE
	uint16 count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_PARTY_SHARE, 0x0f35);

// [Stingor] ZC (server -> client) : un Flag Graffiti posé au sol — l'emblème de
// la guilde du lanceur, que le client peint sur (2 × niveau + 1)² cases autour de
// l'unité. Le retrait passe par le ZC_SKILL_DISAPPEAR ordinaire.
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES : un client
// qui ne connaît pas l'opcode vide son tampon de réception. Une session qui
// fait sa première annonce après avoir vu l'unité la reçoit à ce moment-là.
//
// Layout: [type:2][len:2][unit_id:4][creator_id:4][x:2][y:2][guild_id:4]
//         [emblem_id:4][level:1]
struct PACKET_ZC_MOONLIGHT_FLAG_GRAFFITI {
	int16  packetType;
	int16  packetLength;
	uint32 unit_id;     ///< l'identifiant de l'unité, celui du retrait
	uint32 creator_id;  ///< le lanceur
	int16  x;
	int16  y;
	uint32 guild_id;
	uint32 emblem_id;   ///< la version de l'emblème à la pose
	uint8  level;       ///< niveau de la compétence : la taille de l'emblème
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_FLAG_GRAFFITI, 0x0f36);

// [Stingor] ZC (server -> client) : le maître d'un monstre — invocation d'un
// joueur ou d'un homoncule, sbire d'un autre monstre. Il suit l'apparition du
// monstre chaque fois que le serveur le montre à une session (apparition dans la
// zone, entrée en vue, entrée sur la carte), et repart si le maître change ;
// master_id = 0 : le monstre n'a plus de maître.
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES : un client
// qui ne connaît pas l'opcode vide son tampon de réception. Une session qui
// fait sa première annonce après avoir vu le monstre le reçoit à ce moment-là.
//
// La même trame décrit aussi le maître d'un COMPAGNON — homoncule, mercenaire,
// familier, élémentaire —, aux sessions vérifiées. master_id est alors le joueur à qui le
// compagnon appartient, jamais 0.
//
// Layout: [type:2][len:2][GID:4][master_id:4]
struct PACKET_ZC_MOONLIGHT_UNIT_MASTER {
	int16  packetType;
	int16  packetLength;
	uint32 GID;        ///< le monstre ou le compagnon
	uint32 master_id;  ///< l'identifiant de bloc de son maître, 0 sans maître
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_UNIT_MASTER, 0x0f37);

// [Stingor] ZC_MOONLIGHT_SERVER_RULES (0x0F38) — les réglages du serveur dont le
// client a besoin pour ne pas les supposer : rayon de vue, niveaux maximum de
// l'homoncule, délai d'attaque après la téléportation de l'homoncule, taxe des
// échoppes de vente et son seuil, plafond de la banque.
//
// Liste de paires clé / valeur : une clé que le client ne connaît pas est
// ignorée, si bien qu'en ajouter une ne casse aucun client.
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES.
//
// Layout: [type:2][len:2] puis N × [key:2][value:4]
enum e_moonclient_server_rule : uint16 {
	MOONCLIENT_RULE_AREA_SIZE           = 1, ///< portée de vue du joueur, pc_view_range (cases)
	MOONCLIENT_RULE_HOM_MAX_LEVEL       = 2, ///< battle_config.hom_max_level
	MOONCLIENT_RULE_HOM_S_MAX_LEVEL     = 3, ///< battle_config.hom_S_max_level
	MOONCLIENT_RULE_HOMUNC_TELEPORT_ACD = 4, ///< battle_config.homunc_teleport_acd (ms)
	MOONCLIENT_RULE_VENDING_TAX         = 5, ///< battle_config.vending_tax (dix-millièmes)
	MOONCLIENT_RULE_VENDING_TAX_MIN     = 6, ///< battle_config.vending_tax_min (zeny)
	MOONCLIENT_RULE_GAME_AREA_SIZE      = 7, ///< battle_config.area_size : portée du JEU (compagnons, PNJ, échoppes)
	MOONCLIENT_RULE_MAX_WALK_PATH       = 8, ///< battle_config.max_walk_path (pas)
	// Le plafond de la banque, MAX_BANK_ZENY : un int64 qu'une valeur de quatre
	// octets ne porte pas, d'où DEUX clés, toujours envoyées ensemble dans la
	// même trame. Chacune porte les 32 bits de sa moitié, en motif brut (une
	// moitié peut se lire négative en int32). Un client qui ne les connaît
	// pas les ignore et garde son plafond.
	MOONCLIENT_RULE_BANK_ZENY_MAX_LOW   = 9,  ///< MAX_BANK_ZENY, bits 0 à 31
	MOONCLIENT_RULE_BANK_ZENY_MAX_HIGH  = 10, ///< MAX_BANK_ZENY, bits 32 à 63
	// Les couleurs du personnage (CZ 0x0F26 et 0x0F5E). 🔴 La cadence des calques
	// est la PREUVE que le serveur sait les recevoir : moonclient n'envoie pas de
	// 0x0F5E avant de l'avoir lue.
	MOONCLIENT_RULE_STYLE_LAYERS_CADENCE_MS  = 11, ///< écart minimal entre deux CZ 0x0F5E (ms)
	MOONCLIENT_RULE_STYLE_BODY_VARIANTS_MAX  = 12, ///< MOONCLIENT_STYLE_MAX_VARIANTS
	MOONCLIENT_RULE_STYLE_LAYERS_MAX         = 13, ///< teintures du personnage rangées (têtes, peaux, suites)
	MOONCLIENT_RULE_HAIR_STYLE_MIN           = 14, ///< MIN_HAIR_STYLE
	MOONCLIENT_RULE_HAIR_STYLE_MAX           = 15, ///< MAX_HAIR_STYLE
	MOONCLIENT_RULE_HAIR_COLOR_MIN           = 16, ///< MIN_HAIR_COLOR
	MOONCLIENT_RULE_HAIR_COLOR_MAX           = 17, ///< MAX_HAIR_COLOR
	MOONCLIENT_RULE_CLOTH_COLOR_MIN          = 18, ///< MIN_CLOTH_COLOR
	MOONCLIENT_RULE_CLOTH_COLOR_MAX          = 19, ///< MAX_CLOTH_COLOR
	MOONCLIENT_RULE_STYLE_LAYERS_BYTES_MINUTE = 20, ///< octets de CZ 0x0F5E reçus par minute, au plus
	MOONCLIENT_RULE_STYLE_ATELIER_CELLS      = 21, ///< distance au styliste, en cases, pour teindre un objet ; 0 : atelier non exigé
	// Les tenues (CZ 0x0F61) : 🔴 moonclient n'en envoie pas avant de l'avoir lue.
	MOONCLIENT_RULE_STYLE_OUTFIT_CADENCE_MS  = 22, ///< écart minimal entre deux CZ 0x0F61 (ms)
	MOONCLIENT_RULE_STYLE_WARDROBE_SLOTS     = 23, ///< rangements de la garde-robe d'un compte
	// Le profil mixte des calques : 🔴 moonclient n'envoie ni reste ni retouche
	// avant de l'avoir lue.
	MOONCLIENT_RULE_STYLE_LAYER_RETOUCHES    = 24, ///< MOONCLIENT_STYLE_LAYER_RETOUCHES_MAX
	// Le dernier numéro de calque accepté : 🔴 moonclient n'envoie pas de peau du
	// corps (calque 6), de compagnon (calque 7) ni d'oiseau ou de chariot (18, 19)
	// avant de l'avoir lue.
	MOONCLIENT_RULE_STYLE_LAYER_LAST         = 25, ///< MOONCLIENT_STYLE_LAYER_CART
	// Les styles hors de vue (CZ 0x0F63) : 🔴 moonclient n'en demande pas avant de
	// l'avoir lue.
	MOONCLIENT_RULE_STYLE_ABSENT_CADENCE_MS  = 26, ///< écart minimal entre deux CZ 0x0F63 (ms)
	MOONCLIENT_RULE_STYLE_ABSENT_IDS_MAX     = 27, ///< MOONCLIENT_STYLE_ABSENT_IDS_MAX
	// La tablée (CH 0x0F65 au serveur de PERSONNAGES) : 🔴 moonclient ne la
	// demande pas avant de l'avoir lue, puisqu'un paquet inconnu y coupe la liaison.
	MOONCLIENT_RULE_STYLE_CHAR_SELECT        = 28, ///< 1 : le serveur de personnages sert 0x0F65
	// Le plafond du SOLDE en poche, MAX_ZENY : un int64 en deux moitiés, comme
	// celui de la banque (clés 9 et 10), toujours envoyées ensemble. Un client
	// qui ne les connaît pas garde son plafond de 2^31-1.
	MOONCLIENT_RULE_ZENY_MAX_LOW             = 29, ///< MAX_ZENY, bits 0 à 31
	MOONCLIENT_RULE_ZENY_MAX_HIGH            = 30, ///< MAX_ZENY, bits 32 à 63
	// Le plafond d'une pile d'objets, MAX_AMOUNT. Un client qui ne la connaît pas
	// garde le plafond d'un rAthena d'usine, 30 000.
	MOONCLIENT_RULE_ITEM_AMOUNT_MAX          = 31, ///< MAX_AMOUNT
	// Le poids total des pièces jointes d'un courrier rodex,
	// battle_config.mail_attachment_weight. mail_setitem compte chaque pièce
	// DÉJÀ jointe quantité × (poids / 10, division entière par objet), et
	// l'AJOUT EN COURS (quantité × poids) / 10, puis refuse au-delà. 0 : aucune
	// limite. Un client qui ne la connaît pas ne peut que dire « trop lourd ».
	MOONCLIENT_RULE_MAIL_ATTACHMENT_WEIGHT   = 32, ///< mail_attachment_weight
	// Le sac de quête (QUEST_INVENTORY_START, mmo.hpp) : les objets marqués
	// `Flags: QuestItem` s'y rangent, hors du sac ordinaire et de son compte.
	// Aucune trame d'objet ne change : c'est la PLACE de l'objet qui dit où il
	// est. La première place part numérotée comme dans ces trames (client_index),
	// et les deux clés partent toujours ensemble. Un client qui ne les connaît
	// pas range ces objets avec les autres.
	MOONCLIENT_RULE_QUEST_INVENTORY_FIRST_SLOT = 33, ///< client_index( QUEST_INVENTORY_START )
	MOONCLIENT_RULE_QUEST_INVENTORY_SIZE       = 34, ///< QUEST_INVENTORY_SIZE (0 : pas de sac de quête)
	// Le plafond d'une pile du COFFRE DE COMPTE, MAX_STORAGE_AMOUNT (le coffre de
	// guilde reste à MAX_AMOUNT). Un retrait se ramène côté serveur à ce que le
	// sac accepte : la fenêtre de quantité peut proposer toute la pile. Un client
	// qui ne la connaît pas garde MOONCLIENT_RULE_ITEM_AMOUNT_MAX au dépôt.
	MOONCLIENT_RULE_STORAGE_AMOUNT_MAX         = 35, ///< MAX_STORAGE_AMOUNT
	// Le plus grand numéro de partition du coffre (lot 5 bis). 🔴 PREUVE que le
	// serveur sert les partitions : moonclient n'envoie ni 0x0F72 ni 0x0F73 avant
	// de l'avoir lue.
	MOONCLIENT_RULE_STORAGE_PARTITION_MAX      = 36, ///< MAX_STORAGE_PARTITION
	// 🔴 PREUVE que le serveur garde les favoris du coffre par pile (lot 5, F1) :
	// moonclient n'envoie ni 0x0F77 ni 0x0F79 avant de l'avoir lue, et suit alors
	// le drapeau de la liste au lieu de sa liste locale.
	MOONCLIENT_RULE_STORAGE_FAVORITES          = 37, ///< 1
	// 🔴 PREUVE que le serveur sert l'armurerie, et la version de son protocole :
	// moonclient n'envoie pas de 0x0F7A avant de l'avoir lue.
	MOONCLIENT_RULE_ARMORY                     = 38, ///< MOONLIGHT_ARMORY_PROTOCOL
	// 🔴 PREUVE que le serveur tient la collection de looks, et la version de
	// son protocole : moonclient n'envoie pas la commande
	// MOONLIGHT_ARMORY_CMD_LOOKS avant de l'avoir lue.
	MOONCLIENT_RULE_ARMORY_LOOKS               = 39, ///< MOONLIGHT_ARMORY_LOOKS_PROTOCOL
	// 🔴 PREUVE que le serveur sert l'organisation de l'armurerie : les gestes
	// groupés, la marque, le verrou et l'ordre des sets, le journal (commandes
	// WITHDRAW_MANY à LOG, ZC 0x0F86 et 0x0F87). moonclient n'envoie ni ces
	// commandes ni l'OPEN de 13 octets avant de l'avoir lue.
	MOONCLIENT_RULE_ARMORY_ORGANIZE            = 40, ///< MOONLIGHT_ARMORY_ORGANIZE_PROTOCOL
	// 🔴 PREUVE que le serveur sert la garde-robe : porter un look, le
	// débloquer (commandes LOOK_WEAR à LOOK_UNLOCK, ZC 0x0F88, bits de la
	// garde-robe du 0x0F84). 0 quand ses tables manquent. moonclient n'envoie
	// ni ces commandes ni le drapeau MOONLIGHT_ARMORY_LOOKS_WARDROBE avant de
	// l'avoir lue.
	MOONCLIENT_RULE_ARMORY_WARDROBE            = 41, ///< MOONLIGHT_ARMORY_WARDROBE_PROTOCOL
	// 42 : RETIRÉE, à ne pas reprendre. Elle annonçait 0x0F8F à 0x0F92 sans numéro
	// de document : l'envoyer ferait parler l'ancienne forme à un client de ce temps.
	// 🔴 PREUVE que le serveur garde les documents du compte Moonlight (carnet
	// survivors, réglages). 0 quand ses tables manquent. moonclient n'envoie ni
	// 0x0F8F ni 0x0F91 avant de l'avoir lue.
	MOONCLIENT_RULE_ACCOUNT_SAVE               = 43, ///< MOONLIGHT_ACCOUNT_SAVE_PROTOCOL
	// 🔴 PREUVE que le serveur sert la fenêtre des tablettes de runes, et la
	// version de son protocole. 0 quand ses tables manquent. moonclient n'envoie
	// pas de 0x0F93 avant de l'avoir lue.
	MOONCLIENT_RULE_RUNE_TABLET                = 44, ///< MOONLIGHT_RUNE_TABLET_PROTOCOL
	// 🔴 PREUVE que le serveur classe les mini-jeux, et la version des règles qu'il
	// classe. 0 quand ses tables manquent. moonclient n'envoie ni 0x0F96, ni 0x0F98,
	// ni 0x0F9A, ni 0x0F9C avant de l'avoir lue.
	MOONCLIENT_RULE_MINIGAME_RANKING           = 45, ///< MOONLIGHT_MINIGAME_RULESET
};

/// La version du protocole des tablettes de runes (0x0F93 et 0x0F94).
#define MOONLIGHT_RUNE_TABLET_PROTOCOL 1

/// La version du protocole des documents de compte (0x0F8F à 0x0F92).
#define MOONLIGHT_ACCOUNT_SAVE_PROTOCOL 1

/// La version du protocole de l'armurerie (CZ 0x0F7A, ZC 0x0F7B à 0x0F83).
#define MOONLIGHT_ARMORY_PROTOCOL 1

/// La version du protocole de la collection de looks (commande LOOKS, ZC
/// 0x0F84 et 0x0F85).
#define MOONLIGHT_ARMORY_LOOKS_PROTOCOL 1

/// La version de l'organisation de l'armurerie (commandes WITHDRAW_MANY à LOG,
/// ZC 0x0F86 et 0x0F87).
#define MOONLIGHT_ARMORY_ORGANIZE_PROTOCOL 1

/// La version de la garde-robe (commandes LOOK_WEAR à LOOK_UNLOCK, ZC 0x0F88).
#define MOONLIGHT_ARMORY_WARDROBE_PROTOCOL 1

struct PACKET_ZC_MOONLIGHT_SERVER_RULES_entry {
	uint16 key;
	int32  value;
} __attribute__((packed));

struct PACKET_ZC_MOONLIGHT_SERVER_RULES {
	int16 packetType;
	int16 packetLength;
	PACKET_ZC_MOONLIGHT_SERVER_RULES_entry rules[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_SERVER_RULES, 0x0f38);

// [Stingor] ZC_MOONLIGHT_CHAT_AUTHOR (0x0F3A) — l'auteur de la ligne de parole
// qui SUIT IMMÉDIATEMENT sur cette session : 0x008D (publique, salon de chat),
// 0x0109 (groupe), 0x017F (guilde), 0x098E (clan) ou 0x02C1 (canal). Ces trames
// partent inchangées ; celle-ci les PRÉCÈDE, et le client l'abandonne si
// l'opcode suivant n'est pas `next_opcode`.
//
// La parole d'un PNJ et les messages système d'un canal n'en ont pas : sa
// présence dit « c'est un joueur qui parle ».
//
// Sous @fakename, l'en-tête porte le FAUX nom, et account_id / char_id valent 0 :
// il ne trahit pas qui se cache derrière.
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES : un client
// qui ne connaît pas l'opcode vide son tampon.
//
// Layout : bloc fixe de 44 octets, puis — si scope = MOONLIGHT_CHAT_CHANNEL
// seulement — le nom du canal (sans '#', sans NUL) jusqu'à packetLength.
enum e_moonlight_chat_scope : uint8 {
	MOONLIGHT_CHAT_PUBLIC  = 1,
	MOONLIGHT_CHAT_PARTY   = 2,
	MOONLIGHT_CHAT_GUILD   = 3,
	MOONLIGHT_CHAT_CLAN    = 4,
	MOONLIGHT_CHAT_CHANNEL = 5,
};

/// channel_type quand la parole ne passe pas par un canal.
#define MOONLIGHT_CHAT_NO_CHANNEL_TYPE 0xFF

struct PACKET_ZC_MOONLIGHT_CHAT_AUTHOR {
	int16  packetType;
	int16  packetLength;      ///< 44 + longueur du nom de canal
	uint16 next_opcode;       ///< opcode de la trame décrite
	uint8  scope;             ///< e_moonlight_chat_scope
	uint8  channel_type;      ///< Channel_Type si scope = CHANNEL, MOONLIGHT_CHAT_NO_CHANNEL_TYPE sinon
	uint32 account_id;        ///< 0 sous @fakename
	uint32 char_id;           ///< 0 sous @fakename
	uint16 header_len;        ///< octets de tête du message formant « [alias ]Nom : », 0 si non reconnu
	uint16 name_offset;       ///< où le nom commence dans cette tête
	char   name[NAME_LENGTH]; ///< le nom AFFICHÉ, terminé par NUL
	// suivi, si scope = CHANNEL, du nom du canal (packetLength - 44 octets)
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_CHAT_AUTHOR, 0x0f3a);

// [Stingor] ZC_MOONLIGHT_QUEST_END (0x0F3B) — POURQUOI une quête quitte le
// journal. Elle PRÉCÈDE le ZC_DEL_QUEST (0x02B4) ordinaire, qui part inchangé.
// Un erasequest d'une quête déjà achevée n'en envoie pas : le client la garde
// pour « Achevée ».
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES.
//
// Layout : [type:2][len:2][quest_id:4][reason:1][next_quest_id:4]  (len = 13)
enum e_moonlight_quest_end : uint8 {
	MOONLIGHT_QUEST_END_COMPLETED = 1, ///< quest_update_status(Q_COMPLETE)
	MOONLIGHT_QUEST_END_ERASED    = 2, ///< quest_delete d'une quête NON achevée
	MOONLIGHT_QUEST_END_REPLACED  = 3, ///< quest_change : next_quest_id la remplace
	MOONLIGHT_QUEST_END_RETIRED   = 4, ///< retirée de la base au rechargement
};

struct PACKET_ZC_MOONLIGHT_QUEST_END {
	int16 packetType;
	int16 packetLength;
	int32 quest_id;
	uint8 reason;        ///< e_moonlight_quest_end
	int32 next_quest_id; ///< la remplaçante si REPLACED, 0 sinon
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_QUEST_END, 0x0f3b);

// [Stingor] ZC_MOONLIGHT_DISCORD_RICH (0x0F3C) — un message du relais Discord,
// ENTIER et décrit : identifiant et nom de l'auteur, avatar, texte où les
// mentions sont résolues mais les emotes GARDÉES (<:nom:id>, <a:nom:id>).
//
// Il part À LA PLACE de ZC_MOONLIGHT_DISCORD_MSG (0x0F08) : le premier morceau d'un message porte le
// riche, les morceaux suivants ne leur partent pas. Un message sans riche leur
// part en 0x0F08. Les autres sessions reçoivent 0x0F08 comme avant.
//
// Avatar : chemin RELATIF au CDN de Discord (`avatars/<uid>/<hash>.png`,
// `embed/avatars/<n>.png`, `guilds/<gid>/users/<uid>/avatars/<hash>.png`),
// vide s'il n'y en a pas. Le client le préfixe et le valide lui-même.
//
// Layout : bloc fixe de 18, puis channel | name | avatar | text, en UTF-8, sans
// NUL, de longueurs channel_len, name_len, avatar_len, text_len.
enum e_moonlight_discord_rich_flag : uint8 {
	MOONLIGHT_DISCORD_RICH_BOT = 0x01, ///< l'auteur est un bot
};

/// Plafond du texte d'un 0x0F3C, en octets UTF-8.
#define MOONLIGHT_DISCORD_RICH_TEXT_MAX 4000

struct PACKET_ZC_MOONLIGHT_DISCORD_RICH {
	int16  packetType;
	int16  packetLength;
	uint64 discord_user_id; ///< 0 = inconnu
	uint8  channel_len;     ///< « gonryun »
	uint8  name_len;        ///< nick > global_name > username
	uint8  avatar_len;      ///< 0 = aucun avatar
	uint8  flags;           ///< e_moonlight_discord_rich_flag
	uint16 text_len;        ///< <= MOONLIGHT_DISCORD_RICH_TEXT_MAX
	// suivi de channel | name | avatar | text
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_DISCORD_RICH, 0x0f3c);

// [Stingor] ZC_MOONLIGHT_EQUIP_ATTRIBUTES (0x0F3D) — ce qu'apporte UNE pièce, ou
// UN ensemble, au moment où il entre ou sort de l'équipement. Le client l'écrit
// dans la case « Attributs d'équipement » de sa discussion.
//
// Il part après l'accusé réussi de pose (0x0999) ou de retrait (0x099A) :
//   - pose    : la pièce, puis chaque ensemble que la pose a formé ;
//   - retrait : chaque ensemble que le retrait a rompu, puis la pièce.
// Rien à la connexion : l'équipement initial ne passe pas par la pose.
//
// Le FAMILIER y dit aussi ce qu'il apporte à son maître (nature PET) :
//   - à l'éclosion, une fois le familier apparu (équipé = 1) ;
//   - au retour dans l'œuf, à l'évolution (l'ancien familier) et quand l'œuf
//     disparaît faute d'intimité, avant que le familier ne s'efface (équipé = 0).
// Rien quand l'intimité change de palier, ni à la pose de l'accessoire. Les
// bonus sont ceux du `Script` de pet_db, joué en capture avec l'intimité du
// moment : seule la branche que cette intimité atteint est relevée.
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES : un client
// qui ne connaît pas l'opcode viderait son tampon de réception.
//
// Les bonus sont ceux de la pièce SEULE : son script, ceux de ses cartes et de ses
// options aléatoires, joués en CAPTURE (script_bonus_capture) — les commandes
// bonus..bonus5 sont relevées au lieu d'être appliquées, l'état du joueur n'est
// pas touché. Un ensemble : son script seul. Un familier : son `Script` seul.
//
// Une entrée, de 23 octets :
//   level 1..5 : une commande `bonus`..`bonus5` du script, telle qu'écrite :
//                type = le bType (enum _sp), values[0..level-1] = ses arguments
//                dans l'ordre (`bonus2 bAddRace,RC_Demon,10` -> {RC_Demon, 10}).
//                Un nom de skill est déjà résolu en identifiant, et l'argument
//                STATUT de bAddEff, bAddEff2, bAddEffWhenHit, bResEff et
//                bAddEffOnSkill est converti en EFST (l'icône), comme dans 0x0F10.
//   level 0    : l'apport propre de la pièce, hors script, values[0] = la valeur :
//                SP_ATK1 = ATK de l'arme, SP_ATK2 = ATK de raffinage,
//                SP_MATK1 = MATK de l'arme (renewal), SP_DEF1 = DEF de la pièce,
//                SP_DEF2 = DEF de raffinage.
// ⚠ Valeurs sur le fil : on AJOUTE en fin, jamais au milieu.
enum e_moonlight_equip_attributes_kind : uint8 {
	MOONLIGHT_EQUIP_ATTRIBUTES_PIECE = 0, ///< id = nameid de la pièce
	MOONLIGHT_EQUIP_ATTRIBUTES_COMBO = 1, ///< id = identifiant de l'ensemble (item_combos)
	MOONLIGHT_EQUIP_ATTRIBUTES_PET   = 2, ///< id = nameid de l'œuf du familier
};

/// Le niveau d'une entrée qui n'est pas une commande bonus : l'apport propre de la pièce.
#define MOONLIGHT_EQUIP_BONUS_OWN 0
/// Le plus d'arguments qu'une commande bonus porte (bonus5).
#define MOONLIGHT_EQUIP_BONUS_VALUES 5

struct PACKET_MOONLIGHT_EQUIP_BONUS {
	uint8  level;   ///< 0 = apport propre, 1..5 = bonus..bonus5
	uint16 type;    ///< enum _sp
	int32  values[MOONLIGHT_EQUIP_BONUS_VALUES];
} __attribute__((packed));

struct PACKET_ZC_MOONLIGHT_EQUIP_ATTRIBUTES {
	int16  packetType;
	int16  packetLength;
	uint8  equipped; ///< 1 = posée / ensemble formé, 0 = retirée / ensemble rompu
	uint8  kind;     ///< e_moonlight_equip_attributes_kind
	uint32 id;
	PACKET_MOONLIGHT_EQUIP_BONUS bonuses[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_EQUIP_ATTRIBUTES, 0x0f3d);

// [Stingor] Le journal des blocages de chat d'un joueur (CZ 0x0F3E -> ZC 0x0F3F),
// pour le menu d'entité du staff.
//
// CZ : [packetType:2][packetLength:2][aid:4]. Fixe 8. L'AID est celui que le
// client voit sur le joueur désigné ; le serveur en tire le personnage EN LIGNE.
//
// 🔴 LA CLÉ DU JOURNAL EST LE NOM DU PERSONNAGE VISÉ. `atcommandlog` range une
// commande sous le compte, le personnage et le nom de son AUTEUR ; la cible n'y
// paraît que dans le texte de la commande (`@mute 60 Nom`, `@unmute Nom`). La
// réponse liste donc les commandes réussies dont le nom final désigne ce
// personnage, à la casse près, comme `map_nick2sd` les a résolues. Un
// personnage renommé perd ses lignes d'avant.
//
// 🔴 Gate SERVEUR : niveau de groupe >= 80, le même que l'inspecteur. La réponse
// nomme le staff qui a agi.
//
// ZC : [packetType:2][packetLength:2][aid:4][status:1], puis une entrée de 33
// octets par blocage, de la plus récente à la plus ancienne, au plus
// MOONLIGHT_CHAT_BLOCKS_MAX. Seul le statut FOUND porte des entrées.
// ⚠ Valeurs sur le fil : on AJOUTE en fin, jamais au milieu.
enum e_moonlight_chat_blocks_status : uint8 {
	MOONLIGHT_CHAT_BLOCKS_FOUND       = 0, ///< le journal a été lu (la liste peut être vide)
	MOONLIGHT_CHAT_BLOCKS_MISSING     = 1, ///< aucun joueur en ligne sous cet AID
	MOONLIGHT_CHAT_BLOCKS_DENIED      = 2, ///< le demandeur n'est pas staff
	MOONLIGHT_CHAT_BLOCKS_LOG_OFF     = 3, ///< log_commands ou sql_logs éteint : rien n'est journalisé en SQL
	MOONLIGHT_CHAT_BLOCKS_READ_FAILED = 4, ///< la requête a échoué (la console du serveur dit pourquoi)
};

enum e_moonlight_chat_block_kind : uint8 {
	MOONLIGHT_CHAT_BLOCK_MUTE   = 0, ///< @mute
	MOONLIGHT_CHAT_BLOCK_UNMUTE = 1, ///< @unmute
};

/// Le plus d'entrées qu'une réponse porte : les plus récentes.
#define MOONLIGHT_CHAT_BLOCKS_MAX 50

struct PACKET_MOONLIGHT_CHAT_BLOCK {
	uint32 date;               ///< secondes depuis 1970, UTC
	int32  minutes;            ///< la durée donnée à @mute ; 0 pour @unmute
	uint8  kind;               ///< e_moonlight_chat_block_kind
	char   author[NAME_LENGTH]; ///< le personnage du staff qui a tapé la commande
} __attribute__((packed));

struct PACKET_CZ_MOONLIGHT_REQ_CHAT_BLOCKS {
	int16  packetType;
	int16  packetLength;
	uint32 aid;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_REQ_CHAT_BLOCKS, 0x0f3e);

struct PACKET_ZC_MOONLIGHT_CHAT_BLOCKS {
	int16  packetType;
	int16  packetLength;
	uint32 aid;     ///< écho de la demande : le client apparie par lui
	uint8  status;  ///< e_moonlight_chat_blocks_status
	PACKET_MOONLIGHT_CHAT_BLOCK entries[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_CHAT_BLOCKS, 0x0f3f);

// [Stingor] Les joueurs en ligne, pour la fenêtre du staff de moonclient
// (CZ 0x0F67 -> ZC 0x0F68) : ce que disent @users, @who et @client, d'un coup,
// avec ce que la session retient de son activité.
//
// CZ : [packetType:2][packetLength:2][request_id:2]. Fixe 6. `request_id` est
// choisi par le client et lui revient en écho : il apparie les trames d'une
// même réponse.
//
// 🔴 Gate SERVEUR : niveau de groupe >= 80, le même que l'inspecteur. En dessous,
// la réponse porte DENIED et aucune entrée. Une demande hors cadence
// (MOONLIGHT_THROTTLE_STAFF_ROSTER) est ignorée, sans réponse.
//
// 🔴 Une session cachée (invisible, ou d'un groupe à session cachée) d'un niveau
// SUPÉRIEUR à celui du demandeur n'est pas listée : la règle de @who.
//
// 🔴 Le MachineGuid ne voyage pas. Seul part un numéro de groupe, le même pour
// les entrées de la réponse qui partagent une machine, ou un compte Moonlight,
// et zéro pour une entrée seule de son espèce. Le numéro du compte Moonlight
// (login.user_id) part en clair : le staff le cite pour retrouver le compte.
//
// ZC : [packetType:2][packetLength:2][request_id:2][status:1][page:1][pages:1],
// puis une entrée de 189 octets par joueur. Une réponse tient en `pages` trames
// envoyées à la suite, de MOONLIGHT_STAFF_ROSTER_PAGE_ENTRIES entrées au plus.
// ⚠ Valeurs sur le fil : on AJOUTE en fin, jamais au milieu.
enum e_moonlight_staff_roster_status : uint8 {
	MOONLIGHT_STAFF_ROSTER_SERVED = 0, ///< la liste suit (elle peut être vide)
	MOONLIGHT_STAFF_ROSTER_DENIED = 1, ///< le demandeur n'est pas staff
};

enum e_moonlight_staff_roster_state : uint32 {
	MOONLIGHT_STAFF_ROSTER_VENDING   = 0x0001, ///< échoppe ouverte
	MOONLIGHT_STAFF_ROSTER_BUYING    = 0x0002, ///< échoppe d'achat ouverte
	MOONLIGHT_STAFF_ROSTER_AUTOTRADE = 0x0004, ///< hors ligne : l'échoppe tient sans client
	MOONLIGHT_STAFF_ROSTER_CHATROOM  = 0x0008, ///< dans un salon de discussion
	MOONLIGHT_STAFF_ROSTER_TRADING   = 0x0010, ///< échange en cours
	MOONLIGHT_STAFF_ROSTER_DEAD      = 0x0020,
	MOONLIGHT_STAFF_ROSTER_SITTING   = 0x0040,
	MOONLIGHT_STAFF_ROSTER_HIDDEN    = 0x0080, ///< invisible, ou session cachée par son groupe
	MOONLIGHT_STAFF_ROSTER_AFK       = 0x0100, ///< absence déclarée par son client
	MOONLIGHT_STAFF_ROSTER_JAILED    = 0x0200,
	MOONLIGHT_STAFF_ROSTER_NPC       = 0x0400, ///< dialogue de PNJ ouvert
	MOONLIGHT_STAFF_ROSTER_STORAGE   = 0x0800, ///< un storage ouvert
};

enum e_moonlight_staff_roster_client : uint8 {
	MOONLIGHT_STAFF_ROSTER_CLIENT_NONE       = 0, ///< aucune poignée de main acceptée
	MOONLIGHT_STAFF_ROSTER_CLIENT_ORIGINAL   = 1,
	MOONLIGHT_STAFF_ROSTER_CLIENT_MOONCLIENT = 2,
};

/// Bit de `client_flags` : la révision déclarée portait des retouches.
#define MOONLIGHT_STAFF_ROSTER_TREE_MODIFIED 0x01
/// L'âge d'une action qui n'a pas eu lieu depuis l'arrivée du personnage.
#define MOONLIGHT_STAFF_ROSTER_NEVER 0xFFFFFFFFu
/// Le plus d'entrées qu'une trame porte.
#define MOONLIGHT_STAFF_ROSTER_PAGE_ENTRIES 64
/// Le plus de trames qu'une réponse compte : `pages` tient sur un octet.
#define MOONLIGHT_STAFF_ROSTER_PAGES_MAX 255

struct PACKET_MOONLIGHT_STAFF_ROSTER_ENTRY {
	uint32 account_id;
	uint32 char_id;
	char   name[NAME_LENGTH];
	char   guild[NAME_LENGTH];   ///< vide : sans guilde
	char   party[NAME_LENGTH];   ///< vide : sans groupe
	char   map[MAP_NAME_LENGTH]; ///< la carte SOURCE quand c'est une instance
	uint16 instance_id;          ///< 0 : pas une instance
	int16  x;
	int16  y;
	uint16 job;
	uint16 base_level;
	uint16 job_level;
	uint8  group_level;
	uint32 state;                ///< e_moonlight_staff_roster_state
	uint32 online_s;             ///< depuis le début de la session de COMPTE
	uint32 character_s;          ///< depuis l'arrivée de ce personnage
	uint32 idle_s;               ///< depuis sa dernière action, tous genres confondus
	// L'âge de la dernière action de chaque genre (e_moon_activity), ou
	// MOONLIGHT_STAFF_ROSTER_NEVER.
	uint32 walk_age_s;
	uint32 fight_age_s;
	uint32 item_age_s;
	uint32 talk_age_s;
	uint32 gesture_age_s;
	uint32 npc_age_s;
	uint32 command_age_s;
	uint8  client;               ///< e_moonlight_staff_roster_client
	uint8  client_flags;         ///< MOONLIGHT_STAFF_ROSTER_TREE_MODIFIED
	int32  patch_index;          ///< -1 : jamais patché, ou sans poignée de main
	char   commit[16];           ///< la révision de moonclient, SANS zéro terminal quand elle remplit le champ
	uint16 machine_group;        ///< 0 : seul connu de sa machine
	uint16 account_group;        ///< 0 : seul de son compte Moonlight
	uint16 cheat_clock;          ///< signalements de dérive d'horloge depuis l'arrivée
	uint16 cheat_cadence;        ///< signalements de cadence trop régulière
	uint16 cheat_client;         ///< rapports du détecteur de son client
	int32  mute_minutes;         ///< minutes de silence restantes ; 0 : aucune
	uint32 moonlight_id;         ///< le compte Moonlight (login.user_id) ; 0 : compte de jeu non rattaché
} __attribute__((packed));

struct PACKET_CZ_MOONLIGHT_REQ_STAFF_ROSTER {
	int16  packetType;
	int16  packetLength;
	uint16 request_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_REQ_STAFF_ROSTER, 0x0f67);

struct PACKET_ZC_MOONLIGHT_STAFF_ROSTER {
	int16  packetType;
	int16  packetLength;
	uint16 request_id; ///< écho de la demande
	uint8  status;     ///< e_moonlight_staff_roster_status
	uint8  page;       ///< rang de cette trame, depuis zéro
	uint8  pages;      ///< trames de la réponse entière : au moins une
	PACKET_MOONLIGHT_STAFF_ROSTER_ENTRY entries[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_STAFF_ROSTER, 0x0f68);

// [Stingor] Le nom ENTIER d'un monstre (ZC 0x0F69), À LA PLACE de ZC 0x0A30 ou
// 0x0ADF chez une session vérifiée, quand ce nom ne tient pas
// dans leur champ de NAME_LENGTH octets. Les autres reçoivent la trame
// d'origine, nom tronqué, octet pour octet comme avant. Un nom qui tient part
// dans la trame d'origine, chez tout le monde.
//
// VARIABLE : [packetType:2][packetLength:2][gid:4][form:1][title_id:4]
// [party_name:24][guild_name:24][position_name:24][title:24], puis le nom, sans
// zéro final : packetLength - 109 octets, au plus MOB_NAME_LENGTH - 1.
// ⚠ Valeurs sur le fil : on AJOUTE en fin, jamais au milieu.
enum e_moonlight_long_name_form : uint8 {
	MOONLIGHT_LONG_NAME_REQNAMEALL = 0, ///< la carte de 0x0A30 : party_name, guild_name, position_name, title_id
	MOONLIGHT_LONG_NAME_NPC        = 1, ///< la carte de 0x0ADF : title seul
};

struct PACKET_ZC_MOONLIGHT_LONG_NAME {
	int16  packetType;
	int16  packetLength;
	uint32 gid;
	uint8  form;     ///< e_moonlight_long_name_form
	int32  title_id;
	char   party_name[NAME_LENGTH];
	char   guild_name[NAME_LENGTH];
	char   position_name[NAME_LENGTH];
	char   title[NAME_LENGTH];
	char   name[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_LONG_NAME, 0x0f69);

// [Stingor] Le rappel de FAIR-PLAY en guerre de guilde (ZC 0x0F6A).
//
// ZC (serveur -> client) : la garde du client a signalé un outil de confort
// pendant cette session (CZ 0x0F0A), et le joueur se trouve sur un château
// pendant une guerre de guilde ouverte. Le client ouvre une fenêtre modale qui
// rappelle la règle et nomme l'outil. Voir cheat_watch.hpp pour la cadence.
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES : un client
// qui ne connaît pas l'opcode vide son tampon de réception.
// Layout: [packetType:2][packetLength:2][tool_name:32]
//   tool_name : le nom d'outil du dernier CZ 0x0F0A, terminé par un zéro.
struct PACKET_ZC_MOONLIGHT_FAIR_PLAY {
	int16 packetType;
	int16 packetLength;
	char  tool_name[sizeof(PACKET_CZ_MOONLIGHT_CHEAT_REPORT::tool_name)];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_FAIR_PLAY, 0x0f6a);

// [Stingor] L'AVANCÉE DES PARCOURS de quêtes du journal de moonclient
// (CZ 0x0F6B -> ZC 0x0F6C) : ce que le client ne voit jamais, les quêtes
// ACHEVÉES — la liste de 0x09F8 ne porte que les quêtes en cours — et les
// variables de personnage qui gardent l'avancée d'un épisode.
//
// CZ : [packetType:2][packetLength:2], puis des noms de variable terminés
// chacun par un zéro, MOONLIGHT_QUEST_PROGRESS_VARS_MAX au plus, de
// MOONLIGHT_QUEST_PROGRESS_NAME_MAX octets au plus, zéro compris.
//
// 🔴 Gate SERVEUR : poignée de main vérifiée, cadence
// MOONLIGHT_THROTTLE_QUEST_PROGRESS. Seules les variables PERMANENTES DE
// PERSONNAGE du demandeur se lisent, et seulement celles dont le nom commence
// par un préfixe de quête (voir clif.cpp) : une variable de script hors de ces
// familles — la réponse d'un contrôle anti-bot, par exemple — n'est jamais dite.
// Un nom qu'aucun script ne connaît vaut 0, sans être inscrit dans la table des
// noms du serveur.
//
// ZC : [packetType:2][packetLength:2][quest_count:2][var_count:2], puis
// quest_count × uint32 quest_id (les quêtes à l'état achevé du journal du
// personnage), puis var_count × { int32 value; char name[] terminé par un
// zéro }, dans l'ordre de la demande, noms refusés omis.
#define MOONLIGHT_QUEST_PROGRESS_VARS_MAX 64
#define MOONLIGHT_QUEST_PROGRESS_NAME_MAX 32

struct PACKET_CZ_MOONLIGHT_QUEST_PROGRESS_REQ {
	int16 packetType;
	int16 packetLength;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_QUEST_PROGRESS_REQ, 0x0f6b);

struct PACKET_ZC_MOONLIGHT_QUEST_PROGRESS {
	int16  packetType;
	int16  packetLength;
	uint16 quest_count;
	uint16 var_count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_QUEST_PROGRESS, 0x0f6c);

// [Stingor] CZ (client -> server) : le joueur ARRÊTE la conversation du PNJ,
// quel que soit ce que le script attend.
// Layout: [packetType:2][npc_id:4], longueur fixe.
//
// 🔴 POURQUOI CZ_CLOSE_DIALOG (0x0146) NE SUFFIT PAS : pendant un « next » ou
// un « close2 », le script est à l'état STOP, et une fermeture le fait passer à
// RUN — il CONTINUE. Ce paquet-ci termine le script dans tous les états, comme le
// délai d'inactivité de SECURE_NPCTIMEOUT : `pc_close_npc`, puis
// ZC_CLEAR_DIALOG si plus rien n'est attaché.
//
// Aucune garde de poignée de main : on n'arrête que SON script, ce qu'une
// déconnexion fait aussi bien.
struct PACKET_CZ_MOONLIGHT_NPC_ABORT {
	int16  packetType;
	uint32 npc_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_NPC_ABORT, 0x0f6d);

// [Stingor] ZC : LE TRACEUR DU STAFF. Une variable ou une quête vient de changer
// chez un membre du staff qui a allumé sa famille dans le réglage 34
// (MOONCLIENT_SETTING_STAFF_TRACE, masque e_moonlight_staff_trace). Voir
// staff_trace.hpp pour les portes, le destinataire et le plafond par seconde.
//
// Layout: [packetType:2][packetLength:2][kind:1][scope:1][source:1][is_string:1]
//         [npc_id:4][array_index:4][quest_id:4][before_num:8][after_num:8]
//         puis cinq textes terminés chacun par un zéro, de
//         MOONLIGHT_STAFF_TRACE_TEXT_MAX octets au plus : le nom de la variable,
//         sa valeur avant, sa valeur après (vides pour un entier), le nom
//         unique du PNJ, la fonction de script en cours (vides hors script).
//   kind        : 1 variable, 2 quête, 3 annonces tues (leur nombre dans
//                 before_num) — e_moonlight_staff_trace_kind.
//   scope       : 1 `var`, 2 `#var`, 3 `##var`, 4 `@var`, 5 `.var`, 6 `'var` ;
//                 0 pour une quête.
//   source      : 0 code du serveur, 1 script, 2 commande @.
//   npc_id      : le PNJ dont le script tourne, 0 sinon.
//   array_index : l'indice dans un tableau, 0 pour un scalaire.
//   before_num, after_num : un entier, ou pour une quête l'état du journal
//                 (0 inactive, 1 active, 2 achevée, -1 absente).
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES, de groupe 80 au moins.
struct PACKET_ZC_MOONLIGHT_STAFF_TRACE {
	int16  packetType;
	int16  packetLength;
	uint8  kind;
	uint8  scope;
	uint8  source;
	uint8  is_string;
	uint32 npc_id;
	uint32 array_index;
	int32  quest_id;
	int64  before_num;
	int64  after_num;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_STAFF_TRACE, 0x0f6e);

// [Stingor] ZC : LA PRÉSENCE de moonclient (ADR 0156 de moonclient). Répond au
// CZ_UI_OPEN natif de type IN_UI_ATTENDANCE, au 0x0AEF natif et à
// CZ_MOONLIGHT_ATTENDANCE_COLLECT, et part à la connexion, fenêtre à ouvrir,
// quand le jour n'est pas réclamé ou qu'une récompense du site attend.
// Remplace ZC_UI_OPEN 7 et 0x0AF0, qui ne partent plus.
//
// Layout: [packetType:2][packetLength:2][open:1][result:1][cycleLength:1]
//         [claimedDays:1][claimedToday:1][daysLeft:1][webChargesLeft:1]
//         [webChargesMax:1][webClaimedMask:4][webPendingMask:4]
//         [webPendingCount:1][secondsUntilReset:4][cycleStart:4], puis
//         entries[] de 8 octets.
//   open          : 1 la fenêtre s'ouvre, 0 elle se met à jour si elle l'est.
//   result        : e_moonlight_attendance_result.
//   daysLeft      : jours de calendrier restant dans le mois, aujourd'hui
//                   compris : le cycle finit avec son mois.
//   webClaimedMask: bit d-1, la récompense d a été réclamée par le site.
//   webPendingMask: bit d-1, la récompense d du cycle, réclamée sur le site,
//                   attend d'être récupérée en jeu.
//   webPendingCount: toutes les récompenses du site qui attendent, cycles
//                   passés compris (255 au plus).
//   cycleStart    : AAAAMMJJ, 0 sans cycle ouvert.
//                   Présence fermée avant son ouverture : le jour où elle
//                   ouvre, et entries porte l'édition à venir, en aperçu.
//   entries       : le calendrier, un bloc par item ; un jour à plusieurs
//                   items a plusieurs blocs. flags bit 0 : jour-palier.
//                   En tête, les blocs du bonus de date d'aujourd'hui, s'il y
//                   en a un, avec day = 0 (jamais palier) : une réclamation
//                   faite ce jour-là les reçoit en plus de son jour du cycle.
enum e_moonlight_attendance_result : uint8 {
	MOONLIGHT_ATTENDANCE_STATE = 0,
	MOONLIGHT_ATTENDANCE_CLAIMED = 1,
	MOONLIGHT_ATTENDANCE_ALREADY_CLAIMED = 2,
	MOONLIGHT_ATTENDANCE_CLOSED = 3,
	MOONLIGHT_ATTENDANCE_CLAIMED_BY_MAIL = 4,
	// Les récompenses du site ont été récupérées par ce personnage ; une
	// partie est partie par RODEX faute de place, ou non.
	MOONLIGHT_ATTENDANCE_COLLECTED = 5,
	MOONLIGHT_ATTENDANCE_COLLECTED_BY_MAIL = 6,
};

#define MOONLIGHT_ATTENDANCE_FLAG_MILESTONE 0x01
// Le bloc ne porte pas d'item : `amount` points d'event (#KAFRAPOINTS),
// crédités au compte de jeu qui reçoit ; `itemId` vaut 0.
#define MOONLIGHT_ATTENDANCE_FLAG_EVENT_POINTS 0x02

struct PACKET_ZC_MOONLIGHT_ATTENDANCE_sub {
	uint8  day;
	uint8  flags;
	uint32 itemId;
	uint16 amount;
} __attribute__((packed));

struct PACKET_ZC_MOONLIGHT_ATTENDANCE {
	int16  packetType;
	int16  packetLength;
	uint8  open;
	uint8  result;
	uint8  cycleLength;
	uint8  claimedDays;
	uint8  claimedToday;
	uint8  daysLeft;
	uint8  webChargesLeft;
	uint8  webChargesMax;
	uint32 webClaimedMask;
	uint32 webPendingMask;
	uint8  webPendingCount;
	uint32 secondsUntilReset;
	uint32 cycleStart;
	struct PACKET_ZC_MOONLIGHT_ATTENDANCE_sub entries[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ATTENDANCE, 0x0f6f);

// [Stingor] CZ : « Je récupère mes récompenses de présence réclamées sur le
// site. » Toutes celles qui attendent le compte Moonlight se livrent au
// personnage qui envoie (inventaire, RODEX faute de place), avec le bonus de
// leur date ; le serveur répond par ZC_MOONLIGHT_ATTENDANCE (result COLLECTED).
// Layout: [packetType:2], longueur fixe. Garde : client_verified et la
// permission de la présence ; une ligne se gagne par UPDATE conditionnel.
struct PACKET_CZ_MOONLIGHT_ATTENDANCE_COLLECT {
	int16 packetType;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_ATTENDANCE_COLLECT, 0x0f70);

// [Stingor] LES ÉVÉNEMENTS EN COURS (ZC 0x0F71), que moonclient montre en
// pastilles sous sa minimap : WoE, event exp, event drop, invasion, Happy Hour
// du champ de bataille. Voir moonlight_events.hpp.
//
// ZC (serveur -> client) : l'état ENTIER, jamais une différence. Il part à
// l'arrivée sur une carte, et à toutes les sessions à chaque changement. Aucun
// bloc : rien n'est en cours.
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES : un client qui ne connaît pas l'opcode
// vide son tampon de réception.
// Layout: [packetType:2][packetLength:2] puis N x [kind:1][flags:1]
//         [secondsLeft:4][value:2][detail:32]
//   kind        : e_moonlight_event.
//   flags       : réservé, 0.
//   secondsLeft : ce qui reste, en secondes, à l'envoi ; 0 si la fin n'est pas
//                 connue.
//   value       : l'ampleur en pourcent (x2 = 200) ; 0 si elle ne se dit pas.
//   detail      : le château en jeu, la carte envahie... terminé par un zéro,
//                 vide sinon.
struct PACKET_ZC_MOONLIGHT_EVENTS_sub {
	uint8  kind;
	uint8  flags;
	uint32 secondsLeft;
	uint16 value;
	char   detail[32];
} __attribute__((packed));

struct PACKET_ZC_MOONLIGHT_EVENTS {
	int16  packetType;
	int16  packetLength;
	struct PACKET_ZC_MOONLIGHT_EVENTS_sub entries[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_EVENTS, 0x0f71);


// [Stingor] ZC_MOONLIGHT_INSTANCE_INFO (0x0F40) — ce que la fenêtre d'instance
// ne lit pas dans 0x02CB / 0x02CD : la difficulté (HM) et le mode turbo choisis
// à la création, à qui appartient l'instance, qui peut la détruire, et ses
// durées TOTALES (de quoi dessiner une jauge).
//
// Il part juste APRÈS chaque 0x02CB, 0x02CD et 0x02CE de type IN_NOTIFY, et à
// la première annonce de capacités. Un exemplaire par destinataire : may_destroy et
// on_instance_map sont les siens.
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES.
//
// Les échéances de 0x02CD sont en secondes Unix de l'horloge du SERVEUR :
// server_time permet au client de les lire sans dépendre de la sienne.
struct PACKET_ZC_MOONLIGHT_INSTANCE_INFO {
	int16  packetType;
	int16  packetLength;
	uint32 server_time;    ///< time(nullptr) à l'envoi
	uint32 duration_limit; ///< durée de vie totale (instance_db Limit), s ; 0 = infinie
	uint32 idle_timeout;   ///< délai de fermeture à vide (IdleTimeOut), s ; 0 = aucun
	int16  hardmode;       ///< variable d'instance 'hm ; 1 = difficulté de base
	uint8  turbo;          ///< variable d'instance 'turbo, 0 ou 1
	uint8  mode;           ///< e_instance_mode : 1 personnage, 2 groupe, 3 guilde, 4 clan
	uint8  destroyable;    ///< instance_db Destroyable
	uint8  may_destroy;    ///< ce destinataire est celui que le serveur laisse détruire
	uint8  on_instance_map;///< ce destinataire est sur une carte d'instance : il ne peut rien détruire
	uint16 players_inside; ///< joueurs sur les cartes de l'instance
	char   owner_name[NAME_LENGTH]; ///< groupe, guilde, personnage ou clan propriétaire
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_INSTANCE_INFO, 0x0f40);

// [Stingor] Le MARCHÉ de moonclient (CZ 0x0F41 -> ZC 0x0F42) : toutes les
// échoppes ouvertes du serveur, de vente ou d'achat, autotrade compris, et les
// boutiques de PNJ, sur toutes les cartes. Il remplace la recherche d'échoppes
// du client d'origine pour qui annonce MOONLIGHT_UI_MARKET (market.cpp).
//
// 🔴 PARTOUT : aucune condition de carte ni de catalogue. Un catalogue
// (searchstores) n'est qu'un raccourci qui ouvre le Marché, sans être consommé.
// 🔴 LECTURE SEULE : rien ici n'ouvre une échoppe à distance ni n'achète. Le
// joueur se rend sur place, et l'achat garde toutes ses gardes, distance comprise.
// 🔴 Rien de neuf ne part sans MOONLIGHT_UI_MARKET : une demande d'une session
// qui ne l'a pas annoncé est ignorée.
//
// CZ : l'en-tête, puis des identifiants d'item (vide = tous). Le CLIENT résout
// le nom saisi en identifiants dans sa propre table : ce sont les noms que le
// joueur lit. Au plus MOONLIGHT_MARKET_MAX_IDS.
// `store_id` non nul demande le contenu d'UNE échoppe, ou d'un PNJ (« Voir ») :
// les identifiants et les filtres sont alors ignorés. Pour un PNJ, `store_id`
// est son identifiant de bloc et `owner_aid` vaut 0.
//
// ZC : la réponse se découpe en `part_count` trames de MOONLIGHT_MARKET_PER_PART
// entrées au plus, numérotées par `part` depuis zéro ; `query_id` est l'écho de la
// demande, pour qu'un client jette une trame d'une demande périmée. Un refus part
// en une trame sans entrée. Au plus MOONLIGHT_MARKET_MAX_RESULTS entrées en tout ;
// `truncated` dit qu'il y en avait davantage. Le statut OPEN (catalogue,
// @shopsearch) porte dans `query` la saisie à poser.
//
// Le serveur filtre (sorte, items, famille, raffinement, prix, cartes,
// options) ; le client trie et pagine. Le délai entre deux demandes est
// battle_config.moon_market_query_delay (ms).
//
// ⚠ Valeurs sur le fil : on AJOUTE en fin, jamais au milieu.
enum e_moonlight_market_kind : uint8 {
	MOONLIGHT_MARKET_VENDING = 0, ///< échoppes de vente
	MOONLIGHT_MARKET_BUYING  = 1, ///< boutiques d'achat
	MOONLIGHT_MARKET_NPC     = 2, ///< boutiques de PNJ (shop_finder.cpp)
};

enum e_moonlight_market_category : uint8 {
	MOONLIGHT_MARKET_ANY_TYPE   = 0,
	MOONLIGHT_MARKET_USABLE     = 1, ///< IT_HEALING, IT_USABLE, IT_DELAYCONSUME, IT_CASH
	MOONLIGHT_MARKET_WEAPON     = 2, ///< IT_WEAPON
	MOONLIGHT_MARKET_ARMOR      = 3, ///< IT_ARMOR, IT_SHADOWGEAR
	MOONLIGHT_MARKET_CARD       = 4, ///< IT_CARD
	MOONLIGHT_MARKET_ETC        = 5, ///< IT_ETC
	MOONLIGHT_MARKET_AMMO       = 6, ///< IT_AMMO
	MOONLIGHT_MARKET_PET        = 7, ///< IT_PETEGG, IT_PETARMOR
};

enum e_moonlight_market_flag : uint8 {
	MOONLIGHT_MARKET_WITH_CARDS   = 0x01, ///< au moins une carte sertie
	MOONLIGHT_MARKET_WITH_OPTIONS = 0x02, ///< au moins une option aléatoire
	/// COMPARER l'échoppe de `owner_aid` (sorte vente ou achat) : le serveur prend
	/// pour items cherchés tous ceux qu'elle porte, à la place de la queue. Ses
	/// propres lignes restent dans la réponse, comme référence ; le client les
	/// reconnaît à leur `owner_aid`.
	MOONLIGHT_MARKET_COMPARE      = 0x04,
};

enum e_moonlight_market_status : uint8 {
	MOONLIGHT_MARKET_OK          = 0, ///< les résultats (la liste peut être vide)
	MOONLIGHT_MARKET_OPEN        = 1, ///< le serveur ouvre la fenêtre (catalogue, @shopsearch) ; aucune entrée
	MOONLIGHT_MARKET_NOT_IN_TOWN = 2, ///< PLUS ÉMIS (le Marché se consulte partout) ; valeur réservée
	MOONLIGHT_MARKET_TOO_SOON    = 3, ///< moins de moon_market_query_delay depuis la demande précédente
	MOONLIGHT_MARKET_STORE_GONE  = 4, ///< l'échoppe ou le PNJ demandé n'est plus là
	MOONLIGHT_MARKET_BAD_REQUEST = 5, ///< longueur fausse, trop d'identifiants, sorte inconnue
};

/// Le plus d'identifiants qu'une demande porte.
#define MOONLIGHT_MARKET_MAX_IDS 200
/// Le plus d'entrées qu'une réponse porte, toutes trames comprises.
#define MOONLIGHT_MARKET_MAX_RESULTS 600
/// Le plus d'entrées qu'une trame porte.
#define MOONLIGHT_MARKET_PER_PART 50
/// La place du nom d'une monnaie de points (pointshop_str).
#define MOONLIGHT_MARKET_CURRENCY_LENGTH 32

struct PACKET_MOONLIGHT_MARKET_ITEM_ID {
	uint32 itemId;
} __attribute__((packed));

struct PACKET_CZ_MOONLIGHT_MARKET_REQ {
	int16  packetType;
	int16  packetLength;
	uint16 query_id;   ///< choisi par le client, renvoyé en écho
	uint8  kind;       ///< e_moonlight_market_kind
	uint8  category;   ///< e_moonlight_market_category
	uint8  refine_min;
	uint8  refine_max; ///< bornes comprises
	uint8  flags;      ///< e_moonlight_market_flag
	uint32 price_min;
	uint32 price_max;  ///< 0 = sans plafond
	uint32 store_id;   ///< non nul : le contenu de cette échoppe, ou de ce PNJ, seul
	uint32 owner_aid;  ///< le compte de son marchand ; 0 pour un PNJ
	PACKET_MOONLIGHT_MARKET_ITEM_ID items[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_MARKET_REQ, 0x0f41);

struct PACKET_MOONLIGHT_MARKET_ENTRY {
	uint32 store_id;   ///< vender_id, buyer_id, ou l'identifiant de bloc du PNJ
	uint32 owner_aid;  ///< le compte du marchand ; 0 pour un PNJ
	uint32 itemId;
	int32 amount;     ///< PNJ : le stock d'un marketshop ou d'un troc limité ; 0 = illimité
	uint32 price;      ///< prix unitaire, dans la monnaie ; PNJ : celui que CE joueur paierait (remise de pc_modifybuyvalue si la boutique l'admet) ; troc : les zeny en plus des items
	uint8  refine;
	uint8  grade;
	uint8  identified;
	uint8  damaged;
	uint8  autotrade;  ///< le marchand est hors ligne
	uint32 cards[MAX_SLOTS];
	struct ItemOptions options[MAX_ITEM_RDM_OPT];
	char   map[MAP_NAME_LENGTH_EXT];
	uint16 x;
	uint16 y;
	char   title[MESSAGE_SIZE]; ///< le titre de l'échoppe, ou le nom visible du PNJ
	uint8  currency;   ///< e_shop_currency (shop_finder.hpp) ; 0 (zeny) pour une échoppe
	uint32 currency_item; ///< la monnaie d'un itemshop
	char   currency_name[MOONLIGHT_MARKET_CURRENCY_LENGTH]; ///< la variable d'un pointshop
} __attribute__((packed));

struct PACKET_ZC_MOONLIGHT_MARKET {
	int16  packetType;
	int16  packetLength;
	uint16 query_id;   ///< écho de la demande ; 0 pour MOONLIGHT_MARKET_OPEN
	uint8  status;     ///< e_moonlight_market_status
	uint8  kind;       ///< écho de la demande
	uint16 part;       ///< rang de cette trame, depuis 0
	uint16 part_count; ///< trames de la réponse
	uint16 total;      ///< entrées de la réponse entière
	uint8  truncated;  ///< il y avait plus de MOONLIGHT_MARKET_MAX_RESULTS entrées
	uint32 store_id;   ///< écho de la demande
	uint32 owner_aid;  ///< écho de la demande
	uint8  reserved;   ///< toujours 0 ; garde la disposition des champs qui suivent
	char   query[ITEM_NAME_LENGTH]; ///< OPEN : la saisie à poser — un ID, ou un nom ; vide sinon
	PACKET_MOONLIGHT_MARKET_ENTRY entries[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_MARKET, 0x0f42);

// ── [Stingor] Habit du GM (CZ 0x0F43, ZC 0x0F44) ────────────────────────────
//
// Un administrateur (niveau de groupe 99) choisit d'apparaître sous le corps et
// l'épée du personnage GM. Le choix est retenu dans la variable de personnage
// `moonclient_gm_outfit`, et ne vaut que tant que le niveau tient.

// CZ (client -> server): porter (1) ou quitter (0) l'habit. Fixe 5.
// Gate niveau de groupe >= 99 DANS le handler ; refusé sans un mot sinon.
// Layout: [type:2][len:2][worn:1]
struct PACKET_CZ_MOONLIGHT_GM_OUTFIT {
	int16 packetType;
	int16 packetLength;
	uint8 worn;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_GM_OUTFIT, 0x0f43);

// ZC (server -> client): le joueur `GID` porte, ou quitte, l'habit. Fixe 9.
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES : un client qui
// ne connaît pas l'opcode vide son tampon de réception. À l'apparition et à
// l'entrée en vue, il ne part que pour un joueur qui le PORTE : l'absence vaut
// « habit du métier ». Le basculement part dans les deux sens, à toute la zone,
// le joueur compris. Une session qui fait sa première annonce après avoir vu les joueurs
// reçoit alors l'habit de ceux qui le portent.
// Layout: [type:2][len:2][GID:4][worn:1]
struct PACKET_ZC_MOONLIGHT_GM_OUTFIT {
	int16  packetType;
	int16  packetLength;
	uint32 GID;
	uint8  worn;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_GM_OUTFIT, 0x0f44);

// ── [Stingor] Les éditions de carte de moonclient (CZ 0x0F45 et 0x0F49, ZC 0x0F46
// à 0x0F48) ───────────────────────────────────────────────────────────────────────
//
// Le serveur tient UN document d'édition par carte (le YAML de l'éditeur de carte
// de moonclient), avec une révision qui croît de 1 à chaque enregistrement
// accepté. Il ne lit pas le YAML : il range un texte compressé par zlib, et le
// redistribue. Voir map_edits.hpp, et l'ADR 0124 de moonclient.
//
// 🔴 RIEN DE TOUT CELA NE PART À UNE SESSION QUI N'A PAS ANNONCÉ
// MOONLIGHT_UI_MAP_EDITS : un client qui ne connaît pas l'opcode vide son tampon.
//
// Le document voyage en MORCEAUX du flux compressé, dans l'ordre. Chaque morceau
// dit le total compressé, la taille du texte et son décalage ; le décalage 0
// ouvre un transfert, le morceau qui atteint le total le ferme. La queue des
// paquets PUT et DOC (packetLength - sizeof) porte les octets du morceau.

// Un morceau envoyé par le client. 🔴 Le client envoie les morceaux d'affilée :
// le tampon de réception d'origine (RFIFO_SIZE, socket.cpp, 2 Kio) en coupe un
// en deux, et socket.cpp ferme une session dont le tampon est plein. Une session
// qui annonce MOONLIGHT_UI_MAP_EDITS reçoit donc MOONCLIENT_MAP_EDIT_RFIFO, et
// clif_parse attend la fin d'un paquet coupé qui tient dans le tampon.
#define MOONCLIENT_MAP_EDIT_PUT_CHUNK 1024
#define MOONCLIENT_MAP_EDIT_RFIFO (64 * 1024)
// Un morceau envoyé au client. packetLength est un int16.
#define MOONCLIENT_MAP_EDIT_DOC_CHUNK 16384
// Les plafonds d'un document : compressé, puis en texte. 256 Kio restent loin
// des 1 Mio d'envoi en attente au-delà desquels une session est fermée.
#define MOONCLIENT_MAP_EDIT_MAX_ZIPPED (256 * 1024)
#define MOONCLIENT_MAP_EDIT_MAX_TEXT (4 * 1024 * 1024)

// CZ (client -> serveur) : un morceau du document qu'enregistre le staff, fondé
// sur `base_revision`. VARIABLE : au plus MOONCLIENT_MAP_EDIT_PUT_CHUNK octets en
// queue. Gate session vérifiée et moonclient_map_edit_level DANS le handler.
// Layout: [type:2][len:2][map:16][base_revision:4][zipped_size:4][text_size:4]
//         [offset:4] puis les octets du morceau
struct PACKET_CZ_MOONCLIENT_MAP_EDIT_PUT {
	int16  packetType;
	int16  packetLength;
	char   map[MAP_NAME_LENGTH_EXT];
	uint32 base_revision;
	uint32 zipped_size;
	uint32 text_size;
	uint32 offset;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONCLIENT_MAP_EDIT_PUT, 0x0f45);

// ZC (serveur -> client) : le verdict d'un envoi, à son auteur. Fixe 25.
// `revision` : la nouvelle si accepté, celle que le serveur détient si périmé.
// Layout: [type:2][len:2][map:16][result:1][revision:4]
struct PACKET_ZC_MOONCLIENT_MAP_EDIT_RESULT {
	int16  packetType;
	int16  packetLength;
	char   map[MAP_NAME_LENGTH_EXT];
	uint8  result;  ///< e_moonclient_map_edit_result
	uint32 revision;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONCLIENT_MAP_EDIT_RESULT, 0x0f46);

// ZC (serveur -> client) : un morceau d'un document servi. VARIABLE : au plus
// MOONCLIENT_MAP_EDIT_DOC_CHUNK octets en queue.
// Layout: [type:2][len:2][map:16][revision:4][zipped_size:4][text_size:4]
//         [offset:4][author:24] puis les octets du morceau
struct PACKET_ZC_MOONCLIENT_MAP_EDIT_DOC {
	int16  packetType;
	int16  packetLength;
	char   map[MAP_NAME_LENGTH_EXT];
	uint32 revision;
	uint32 zipped_size;
	uint32 text_size;
	uint32 offset;
	char   author[NAME_LENGTH];  ///< le personnage qui l'a enregistré
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONCLIENT_MAP_EDIT_DOC, 0x0f47);

// ZC (serveur -> client) : la révision que le serveur détient pour la carte où
// se tient le joueur — 0 : aucune —, et s'il peut publier. Toujours envoyée à
// l'entrée sur une carte, et à la première annonce de capacités. Fixe 25.
// Layout: [type:2][len:2][map:16][revision:4][can_publish:1]
struct PACKET_ZC_MOONCLIENT_MAP_EDIT_REVISION {
	int16  packetType;
	int16  packetLength;
	char   map[MAP_NAME_LENGTH_EXT];
	uint32 revision;
	uint8  can_publish;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONCLIENT_MAP_EDIT_REVISION, 0x0f48);

// CZ (client -> serveur) : demander le document de la carte où se tient le
// joueur. Fixe 20. Servi au plus une fois toutes les
// MOONCLIENT_MAP_EDIT_GET_DELAY millisecondes par session.
// Layout: [type:2][len:2][map:16]
struct PACKET_CZ_MOONCLIENT_MAP_EDIT_GET {
	int16 packetType;
	int16 packetLength;
	char  map[MAP_NAME_LENGTH_EXT];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONCLIENT_MAP_EDIT_GET, 0x0f49);

// ── [Stingor] L'élément d'attaque d'un joueur (ZC 0x0F4A) ─────────────────────
//
// ZC (serveur -> client) : l'élément que porte l'attaque normale du joueur `GID`,
// main droite, dans l'ordre de priorité du calcul des dégâts : celui de l'arme
// (endow compris), la flèche ou la munition pour une arme qui en tire, les
// charmes d'esprit au complet, puis Enchant Arms. moonclient en tire la lueur
// élémentaire de la flèche et le halo de l'arme. Fixe 9.
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES : un client
// qui ne connaît pas l'opcode vide son tampon de réception.
// 🔴 PAS D'AVANTAGE AU COMBAT : sur une carte d'affrontement (map_flag_vs2 : PvP,
// GvG, château, donjon de guilde, champ de bataille) et pendant un duel, le
// paquet ne part qu'au joueur lui-même. Ceux qui le voient reçoivent `none` au
// moment où il passe sous cette règle sans changer de carte.
// À l'apparition et à l'entrée en vue, rien ne part pour l'élément neutre :
// l'absence vaut « aucun ».
// Layout: [type:2][len:2][GID:4][element:1]
//   element : e_element, ELE_NEUTRAL (0) .. ELE_UNDEAD (9), ou
//   MOONLIGHT_ATTACK_ELEMENT_NONE (0xFF) : aucun élément à montrer.
static constexpr uint8 MOONLIGHT_ATTACK_ELEMENT_NONE = 0xFF;
struct PACKET_ZC_MOONLIGHT_ATTACK_ELEMENT {
	int16  packetType;
	int16  packetLength;
	uint32 GID;
	uint8  element;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ATTACK_ELEMENT, 0x0f4a);

// ── [Stingor] Trophées des mini-jeux de moonclient (CZ 0x0F4B) ──────────────
//
// CZ (client -> serveur) : un trophée gagné à Rojeweled, à Roggle ou au mode
// survivors, des mini-jeux qui se jouent entièrement dans le client. Le serveur
// achève le succès qui lui correspond (table MOONLIGHT_MINIGAME_ACHIEVEMENTS de
// clif.cpp). Fixe 5.
//
// 🔴 C'EST LE CLIENT QUI LE DIT : rien ne prouve la partie. Ces succès ne
// rapportent donc ni objet ni titre ; seulement des points de succès.
// Le client redit tous ses trophées à chaque poignée de main vérifiée : un
// succès déjà achevé est ignoré sans un mot.
// Layout: [type:2][len:2][trophy:1]
//   trophy : rang du trophée, de 0 à MOONLIGHT_MINIGAME_TROPHY_COUNT - 1, dans
//   l'ordre du catalogue de moonclient (ro::sim::MinigameTrophy).
//   Rojeweled et Roggle de 0 à 7, le mode survivors de 8 à 28, Roggle de 29
//   à 35, le Chevalier du mode survivors de 36 à 43, son Voleur de 44 à 51,
//   son Archer de 52 à 59, son Alchemist de 60 à 70, son Paladin de 71 à 78, sa
//   Nuit sans fin de 79 à 81, le Siège de Prontera de 82 à 101.
static constexpr uint8 MOONLIGHT_MINIGAME_TROPHY_COUNT = 102;
struct PACKET_CZ_MOONLIGHT_MINIGAME_TROPHY {
	int16 packetType;
	int16 packetLength;
	uint8 trophy;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_MINIGAME_TROPHY, 0x0f4b);

// ── [Stingor] Classement mondial du mode survivors de moonclient (0x0F4C à 0x0F53)
//
// Le mode survivors se joue entièrement dans le client. Une partie CLASSÉE part
// d'un jeton que le serveur délivre (BEGIN -> TICKET), et finit par ses
// composantes (END -> RESULT) : le serveur les borne, refait le score par la
// formule du client, et range la partie (sql-files/moonclient_survivors.sql).
// Le tableau se demande à part (BOARD -> BOARD). Voir survivors_ranking.cpp, et
// le cahier du lot 8 de moonclient (docs/survivors/lot-8-classement.md).
//
// 🔴 LE JOURNAL D'UNE PARTIE (0x0F52) PART AVANT SON END, en morceaux, pour une
// version de règles qui l'exige (survivors_ranking_rules.cpp) : END refuse alors
// la partie dont le journal n'est pas arrivé entier. Le journal rangé est ce
// qu'un vérificateur rejoue, hors du serveur de carte, pour prouver la partie.
//
// 🔴 RIEN NE PART À UN CLIENT NON VÉRIFIÉ
// (0x80000) dans CZ_MOONLIGHT_UI_CAPS. À chaque annonce qui porte le bit, le
// serveur répond par ZC_MOONLIGHT_SURVIVORS_SERVICE ; le client n'émet aucun CZ
// du service avant de l'avoir reçue. Seule une session moonclient vérifiée et
// chargée est entendue.
//
// Tout est petit-boutiste ; `len` compte la trame entière, en-tête compris. Les
// heures sont des secondes UTC depuis 1970, à l'horloge du serveur.
//
// Valeurs des champs communs :
//   ruleset : version des règles du client (kSurvivorsRulesetVersion).
//   arena   : ArenaRule::arena_id du catalogue du client.
//   class_id: ClassRule::class_id du catalogue du client (pas le job d'apparence).
//   board   : 0 partie classée (graine tirée par le serveur), 1 défi de la
//             semaine (graine de la semaine ISO), 2 Nuit sans fin, depuis le
//             ruleset 17 : la suite de la partie classée que le personnage vient
//             de gagner, au même jeu de règles, à la même arène et à la même
//             classe, une fois. Son TICKET porte la graine et l'heure de cette
//             partie, son END les composantes de la partie ENTIÈRE, et son score
//             est son temps, en pas de 20 ms depuis la victoire. Toute autre
//             valeur se refuse.
//   rank    : 1 pour le premier ; 0 = hors tableau (aucune partie acceptée).
//   name    : 24 octets, terminé par un zéro s'il est plus court, dans le codage
//             des noms du serveur. Le nom du personnage figé à la soumission.

// CZ : demande de jeton. Fixe 11.
// Layout: [type:2][len:2][ruleset:2][arena:2][class:2][board:1]
struct PACKET_CZ_MOONLIGHT_SURVIVORS_BEGIN {
	int16  packetType;
	int16  packetLength;
	uint16 ruleset;
	uint16 arena;
	uint16 class_id;
	uint8  board;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_SURVIVORS_BEGIN, 0x0f4c);

// ZC : le jeton. Fixe 25. Un jeton par personnage, en mémoire du serveur de
// carte ; une demande neuve remplace le précédent, un redémarrage les perd.
// Layout: [type:2][len:2][result:1][ticket:4][seed:8][issued_at:8]
//   result    : 0 accordé, 1 lieu refusé (ni ville ni intérieur, comme la
//               garde du client), 2 compte non rattaché (user_id 0), 3 version
//               de règles ou tableau inconnu, ou Nuit sans victoire à prolonger, 4 trop tôt (une demande par
//               10 s ; un flot de demandes hors cadence n'a plus de réponse).
//               Un refus porte ticket, seed et issued_at nuls.
//   seed      : graine 64 bits de la partie. En défi, la graine de la semaine
//               ISO de issued_at (survivors_seed_of_week).
//   issued_at : l'heure du jeton. Il vaut 24 h après elle.
struct PACKET_ZC_MOONLIGHT_SURVIVORS_TICKET {
	int16  packetType;
	int16  packetLength;
	uint8  result;
	uint32 ticket;
	uint64 seed;
	int64  issued_at;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_SURVIVORS_TICKET, 0x0f4d);

// CZ : les composantes d'une partie finie. Fixe 29.
// Layout: [type:2][len:2][ticket:4][survived_steps:4][kill_points:4][kills:4]
//         [boss_kills:2][level:2][outcome:1][journal_bytes:4]
//   survived_steps : pas de 20 ms.
//   outcome        : 1 tombé, 2 survécu, 3 victoire (SurvivorsOutcome du
//                    client) ; 0 (en cours) et 4 (abandon) ne s'envoient pas.
//   journal_bytes  : la taille du journal de la partie, celle des morceaux
//                    reçus avant END (CZ 0x0F52) ; 0 sans journal.
struct PACKET_CZ_MOONLIGHT_SURVIVORS_END {
	int16  packetType;
	int16  packetLength;
	uint32 ticket;
	uint32 survived_steps;
	uint32 kill_points;
	uint32 kills;
	uint16 boss_kills;
	uint16 level;
	uint8  outcome;
	uint32 journal_bytes;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_SURVIVORS_END, 0x0f4e);

// ZC : le verdict. Fixe 27. Le jeton d'END revient en écho : il apparie la
// réponse. Un END qui redit le dernier jeton consommé reçoit le même RESULT.
// Layout: [type:2][len:2][ticket:4][verdict:1][score:8][rank:2][best:8]
//   verdict : 0 accepté, 1 accepté et record personnel, 2 jeton inconnu,
//             consommé ou expiré, 3 invraisemblable, 4 journal manquant ou
//             incomplet pour une version de règles qui l'exige.
//   score   : recalculé par le serveur (0 pour un jeton inconnu).
//   best    : le meilleur score du compte sur ce tableau, 0 s'il n'y en a pas.
struct PACKET_ZC_MOONLIGHT_SURVIVORS_RESULT {
	int16  packetType;
	int16  packetLength;
	uint32 ticket;
	uint8  verdict;
	uint64 score;
	uint16 rank;
	uint64 best;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_SURVIVORS_RESULT, 0x0f4f);

// CZ : demande du tableau. Fixe 11. Une par 2 s ; en défi, le tableau de la
// semaine en cours du serveur.
// Layout: [type:2][len:2][ruleset:2][arena:2][class:2][board:1]
struct PACKET_CZ_MOONLIGHT_SURVIVORS_BOARD {
	int16  packetType;
	int16  packetLength;
	uint16 ruleset;
	uint16 arena;
	uint16 class_id;
	uint8  board;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_SURVIVORS_BOARD, 0x0f50);

// ZC : les 20 premiers et le rang du demandeur. Variable, 22 + count × 41,
// 842 au plus. Un client déduit la taille d'une entrée de la trame,
// (len - 22) / count, et saute ce qu'il ne connaît pas : une entrée peut
// s'allonger EN FIN sans casser un client ancien.
// Layout: [type:2][len:2][ruleset:2][arena:2][class:2][board:1][own_rank:2]
//         [own_score:8][count:1] puis count × [rank:2][score:8]
//         [survived_steps:4][level:2][verified:1][name:24]
//   own_rank, own_score : le meilleur du demandeur ; 0 sans partie acceptée.
//   verified            : 1 quand le journal de la partie a été rejoué et l'a
//                         prouvée ; 0 tant qu'il ne l'est pas.
struct PACKET_ZC_MOONLIGHT_SURVIVORS_BOARD_entry {
	uint16 rank;
	uint64 score;
	uint32 survived_steps;
	uint16 level;
	uint8  verified;
	char   name[NAME_LENGTH];
} __attribute__((packed));

struct PACKET_ZC_MOONLIGHT_SURVIVORS_BOARD {
	int16  packetType;
	int16  packetLength;
	uint16 ruleset;
	uint16 arena;
	uint16 class_id;
	uint8  board;
	uint16 own_rank;
	uint64 own_score;
	uint8  count;
	PACKET_ZC_MOONLIGHT_SURVIVORS_BOARD_entry entries[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_SURVIVORS_BOARD, 0x0f51);

// Les octets qu'un morceau de journal porte au plus, et le plus long journal
// reçu : au-delà de ce qu'une partie peut écrire, un changement de cap de trois
// octets à chacun de ses pas, dépassement et Nuit sans fin compris.
#define MOONLIGHT_SURVIVORS_JOURNAL_CHUNK 1024
#define MOONLIGHT_SURVIVORS_JOURNAL_MAX (512 * 1024)

// CZ : un morceau du journal d'une partie, pour la vérification par rejeu.
// VARIABLE : 12, puis 1 à MOONLIGHT_SURVIVORS_JOURNAL_CHUNK octets. Rien ne
// répond : RESULT, après END, accuse le journal et la fin d'un coup.
//   ticket : le jeton OUVERT du personnage. Un morceau d'un autre jeton
//            (consommé, remplacé, inconnu) se tait : un renvoi après un RESULT
//            perdu ne dérange rien.
//   offset : la somme des octets déjà partis. 0 ouvre un transfert, et en
//            remplace un resté en route ; chaque morceau suit le précédent.
// Une faute — désordre, morceau vide ou trop long, journal au-delà de
// MOONLIGHT_SURVIVORS_JOURNAL_MAX — annule le transfert entier : seul un
// décalage 0 en rouvre un. La déconnexion jette le transfert en cours.
// Layout: [type:2][len:2][ticket:4][offset:4] puis les octets du morceau
struct PACKET_CZ_MOONLIGHT_SURVIVORS_JOURNAL {
	int16  packetType;
	int16  packetLength;
	uint32 ticket;
	uint32 offset;
	uint8  data[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_SURVIVORS_JOURNAL, 0x0f52);

// ZC : l'annonce du service. Fixe 16. Les versions de règles que le serveur
// classe, bornes comprises, et son heure, qui donne au client l'écart de son
// horloge. Redite à chaque annonce de capacités.
// Layout: [type:2][len:2][ruleset_low:2][ruleset_high:2][server_utc:8]
struct PACKET_ZC_MOONLIGHT_SURVIVORS_SERVICE {
	int16  packetType;
	int16  packetLength;
	uint16 ruleset_low;
	uint16 ruleset_high;
	int64  server_utc;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_SURVIVORS_SERVICE, 0x0f53);

// ── [Stingor] Le vol libre de l'administrateur (CZ 0x0F54) ──────────────────────
//
// CZ (client -> server) : la caméra de moonclient vole librement, et le corps de
// l'administrateur la suit, posé sur la case (x, y) sous elle — murs compris.
// Sans lui, la zone qu'envoie le serveur resterait autour du corps, et la caméra
// n'y verrait plus ni monstre ni PNJ. Fixe 8.
//
// Gate poignée de main moonclient et niveau de groupe >= 99 DANS le handler ;
// refusé sans un mot sinon. Aucune réponse propre : le déplacement part à la
// zone en ZC_HIGHJUMP, le joueur compris.
// Layout: [type:2][len:2][x:2][y:2]
struct PACKET_CZ_MOONLIGHT_FREE_FLIGHT {
	int16 packetType;
	int16 packetLength;
	int16 x;
	int16 y;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_FREE_FLIGHT, 0x0f54);

// ── [Stingor] Le service de voix (ZC 0x0F55) ───────────────────────────────────
//
// ZC (server -> client) : où joindre le serveur voix — l'hôte public et le port
// client de conf/voice_athena.conf (voice_public_host, voice_port). Part à
// la première annonce de capacités de la session. Rien ne part quand voice_public_host est vide : la voix
// est alors fermée pour ce serveur.
//
// Le client s'authentifie auprès du serveur voix par son account_id, son
// char_id et son login_id1, que le map-server lui garantit par l'auth_advisory :
// aucun secret ne transite par ce paquet. Fixe 70.
// Layout: [type:2][len:2][port:2][host:64, NUL-terminé]
struct PACKET_ZC_MOONLIGHT_VOICE_SERVICE {
	int16  packetType;
	int16  packetLength;
	uint16 port;
	char   host[64];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_VOICE_SERVICE, 0x0f55);

// ── [Stingor] La présence en arène du mode survivors (0x0F56, 0x0F57) ───────────
//
// Le client dit qu'il entre en partie de survivors, s'y met en pause ou en sort ;
// le serveur relaie l'état aux sessions qui voient le personnage, à ses amis et
// à sa guilde. Voir survivors_presence.cpp, et le cahier du lot 13 de moonclient
// (docs/survivors/lot-13-presence.md).
//
// 🔴 RIEN NE PART À UN CLIENT NON VÉRIFIÉ
// (0x200000) : un ZC absent de sa table des longueurs lui ferait perdre le fil du
// flux. À chaque annonce qui porte le bit, le serveur répond par un 0x0F57 à
// `account_id` nul, qui lui ANNONCE le service : le client n'émet pas 0x0F56
// avant de l'avoir reçu. Seule une session moonclient vérifiée et chargée est
// entendue.
//
// Valeurs communes :
//   state   : 0 sorti, 1 en partie, 2 en pause. Toute autre valeur se lit 0.
//   arena   : le lieu, qui dit aussi le jeu : jusqu'à 999, ArenaRule::arena_id du
//             catalogue du client ; de 1000 à 1999, une ville du Siège de Midgard ;
//             à partir de 2000, un jeu en fenêtre (2000 Rojeweled, 2001 Roggle).
//   class_id: ClassRule::class_id du catalogue du client.

// CZ : l'état du joueur. Fixe 10. Il part à l'entrée, à la pause, à la reprise
// et à la sortie, une fois par seconde au plus.
// Layout: [type:2][len:2][state:1][arena:2][class:2][flags:1]
//   flags : 0x01 partie classée, 0x02 défi de la semaine, 0x04 cachée : le joueur
//           ne se montre pas, ou lit son bilan. Le serveur n'en dit rien à personne,
//           mais le personnage reste protégé des demandes.
//           0x08 horloge de la partie arrêtée (choix, coffre, arrivée) : ce
//           temps ne compte pas, et ne se relaie pas.
struct PACKET_CZ_MOONLIGHT_SURVIVORS_PRESENCE {
	int16  packetType;
	int16  packetLength;
	uint8  state;
	uint16 arena;
	uint16 class_id;
	uint8  flags;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_SURVIVORS_PRESENCE, 0x0f56);

// ZC : l'état d'un joueur, ou l'annonce du service (`account_id` nul). Fixe 21.
// L'annonce porte dans `arena` la version du service : 1, il distingue les jeux ci-dessus.
// Layout: [type:2][len:2][account_id:4][char_id:4][state:1][arena:2][class:2]
//         [elapsed_s:4]
//   elapsed_s : secondes écoulées depuis l'entrée, à l'heure de l'envoi. Une
//               durée et non une heure : les horloges n'ont pas à s'accorder.
struct PACKET_ZC_MOONLIGHT_SURVIVORS_PRESENCE {
	int16  packetType;
	int16  packetLength;
	uint32 account_id;
	uint32 char_id;
	uint8  state;
	uint16 arena;
	uint16 class_id;
	uint32 elapsed_s;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_SURVIVORS_PRESENCE, 0x0f57);

// ── [Stingor] La coop du mode survivors (0x0F58 à 0x0F5D) ───────────────────────
//
// Le groupe rAthena joue ensemble, de 2 à 4 : chaque client simule toute la
// partie, le serveur tient le salon, tire la graine et relaie les entrées. Voir
// survivors_coop.cpp, et le cahier du lot 14 de moonclient
// (docs/survivors/lot-14-coop.md).
//
// 🔴 RIEN NE PART À UN CLIENT NON VÉRIFIÉ
// (0x400000) : un ZC absent de sa table des longueurs lui ferait perdre le fil du
// flux. À chaque annonce qui porte le bit, le serveur répond par un 0x0F59 à
// l'état fermé, sans refus ni membre, qui lui ANNONCE le service : le client
// n'émet pas 0x0F58 avant de l'avoir reçu. Seule une session moonclient vérifiée
// et chargée est entendue.

// CZ : le joueur et le salon de son groupe. Variable.
// Layout: [type:2][len:2][action:1][blob...]
//   action : 0 entrer (ouvre le salon du groupe si besoin) ;
//            1 prêt, avec la part du joueur, au plus 512 octets, jamais
//              interprétée par le serveur ;
//            2 quitter le salon, ou la partie une fois lancée ;
//            3 le choix du joueur : [class_id:2][first_skill_id:2], relayé aux
//              membres sans être interprété. Un choix qui change annule « prêt »,
//              puisque la part déposée ne le dit plus.
struct PACKET_CZ_MOONLIGHT_SURVIVORS_COOP_LOBBY {
	int16 packetType;
	int16 packetLength;
	uint8 action;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_SURVIVORS_COOP_LOBBY, 0x0f58);

// ZC : l'état du salon, à ses membres, à chaque changement. Variable.
// Layout: [type:2][len:2][state:1][refusals:4][count:1] puis count ×
//         [char_id:4][ready:1][name:24][class_id:2][first_skill_id:2]
//   state    : 0 fermé, 1 salon ouvert, 2 en partie.
//   refusals : bits : 0x01 groupe de plus de 4, 0x02 moins de 2 membres en ligne,
//              0x04 un membre hors ligne, 0x08 un membre ni en ville ni en
//              intérieur, 0x10 un membre non vérifié, 0x20 un membre
//              qui n'est pas au salon.
//   count    : les joueurs du salon, ou de la partie, dans l'ordre des places.
//              Un membre du groupe resté hors du salon n'y figure pas.
struct PACKET_ZC_MOONLIGHT_SURVIVORS_COOP_LOBBY_entry {
	uint32 char_id;
	uint8  ready;
	char   name[NAME_LENGTH];
	uint16 class_id;        // 0 : pas encore de choix
	uint16 first_skill_id;
} __attribute__((packed));
struct PACKET_ZC_MOONLIGHT_SURVIVORS_COOP_LOBBY {
	int16  packetType;
	int16  packetLength;
	uint8  state;
	uint32 refusals;
	uint8  count;
	PACKET_ZC_MOONLIGHT_SURVIVORS_COOP_LOBBY_entry entries[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_SURVIVORS_COOP_LOBBY, 0x0f59);

// ZC : le départ, quand tous les membres du groupe sont prêts et qu'aucune raison
// de refus n'est levée. Il suit le 0x0F59 à l'état 2. Variable.
// Layout: [type:2][len:2][seed:8][input_delay_ticks:1][count:1] puis count ×
//         [char_id:4][blob_len:2][blob], dans l'ordre des places du groupe.
struct PACKET_ZC_MOONLIGHT_SURVIVORS_COOP_START_entry {
	uint32 char_id;
	uint16 blob_len;
} __attribute__((packed));
struct PACKET_ZC_MOONLIGHT_SURVIVORS_COOP_START {
	int16  packetType;
	int16  packetLength;
	uint64 seed;
	uint8  input_delay_ticks;
	uint8  count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_SURVIVORS_COOP_START, 0x0f5a);

// CZ : les entrées du joueur, refusées hors partie. Variable.
// Layout: [type:2][len:2][payload], de 5 à 256 octets : [through_tick:4][count:1], puis
// count entrées de 3 octets, puis éventuellement une empreinte de 12 octets. Le serveur
// note through_tick par joueur, et refuse une trame qui n'apporte pas ses tics neufs.
struct PACKET_CZ_MOONLIGHT_SURVIVORS_COOP_FRAME {
	int16 packetType;
	int16 packetLength;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_SURVIVORS_COOP_FRAME, 0x0f5b);

// ZC : les entrées d'un joueur, aux autres joueurs de la partie, dans l'ordre
// d'arrivée. Variable.
// Layout: [type:2][len:2][char_id:4][payload]
struct PACKET_ZC_MOONLIGHT_SURVIVORS_COOP_FRAME {
	int16  packetType;
	int16  packetLength;
	uint32 char_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_SURVIVORS_COOP_FRAME, 0x0f5c);

// ZC : un joueur a quitté la partie : déconnexion, changement de carte, sortie de
// groupe, ou sa propre demande. Aux joueurs restants, et à lui s'il écoute encore.
// Il suit toutes ses trames relayées : le client fixe le tic du robot sur ce qu'il en
// a reçu. Fixe 12.
// Layout: [type:2][len:2][char_id:4][through_tick:4]
//   through_tick : le dernier noté pour lui, 0 s'il n'a rien envoyé. Indicatif.
struct PACKET_ZC_MOONLIGHT_SURVIVORS_COOP_LEFT {
	int16  packetType;
	int16  packetLength;
	uint32 char_id;
	uint32 through_tick;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_SURVIVORS_COOP_LEFT, 0x0f5d);

// ── [Stingor] Les teintures de calques de moonclient (0x0F5E à 0x0F60) ──────────
//
// À côté de la recette v7 du corps (0x0F26 à 0x0F28, intacte), un joueur teint sa
// tête, sa peau, ses coiffes et sa cape. Voir style_layers.cpp, et dans moonclient
// docs/couleurs-du-personnage/conception.md et l'ADR 0146.
//
// 🔴 RIEN NE PART À UN CLIENT NON VÉRIFIÉ : un ZC
// absent de sa table des longueurs lui ferait perdre le fil du flux.
//
// 🔴 LE SERVEUR NE LIT JAMAIS UNE COULEUR. Il juge la structure de chaque entrée,
// la range et la rediffuse.
//
// UNE ENTRÉE, commune au CZ et au ZC :
//   [taille:1][calque:1][clé:4][profil:1][drapeaux:1][masque:2]
//   puis, pour chaque bit posé du masque (rang 0 à 12, dans l'ordre) :
//       [teinte:int16][saturation:int8][luminosité:int8][absolu:uint8]
//   taille   : 10 + 5 × réglages, de 10 à 75 octets, plus la queue (ci-dessous).
//   calque   : ZC : 1 tête, 2 coiffe, 3 cape, 4 peau, 5 suite du corps.
//              CZ : 1 tête, 4 peau, 5 suite du corps, ou l'EMPLACEMENT d'équipement de l'émetteur,
//              10 à 13 (coiffe haute, du milieu, basse, cape), 14 à 17 (leurs
//              costumes). Jamais un identifiant global : le serveur trouve l'objet
//              dans l'équipement de la session émettrice, et nulle part ailleurs.
//   clé      : tête = coupe << 16 | couleur ; peau = 0 ; suite = clé du corps ;
//              ZC : l'apparence ou la robe AFFICHÉE ;
//              CZ : l'identifiant d'objet ATTENDU à cet emplacement.
//   profil   : 1 = rampes (rangs 0 à 7), 2 = classes de teinte (rangs 0 à 12),
//              3 = suite du corps (rangs 0 à 3, les rampes 9 à 12).
//              La tête et la peau sont au profil 1, la peau au seul rang 0 ;
//              la suite au profil 3 seulement.
//   drapeaux : 0x01 = effacer cette teinture (CZ ; le masque est alors nul, et
//              aucune queue ne suit) ; 0x02 = la queue du profil mixte suit.
//
// LA QUEUE DU PROFIL MIXTE (2026-11-10), derrière les réglages :
//   [masque_reste:2] puis 5 octets par classe de teinte réglée (rangs 0 à 12),
//   [nombre:1] puis nombre × [index:1][rouge:1][vert:1][bleu:1]
//   Le reste ne vaut qu'aux profils 1 (tête, coiffe, cape) et 3 (suite du corps) ;
//   les retouches partout sauf la peau, d'index strictement croissants, jamais à
//   l'index 0 ni en magenta pur, au plus MOONCLIENT_STYLE_LAYER_RETOUCHES_MAX. Une
//   queue vide ne s'envoie pas : un même style s'écrit toujours de la même façon.
//   Un lecteur plus ancien l'enjambe par la taille.
//   taille = 10 + 5 × réglages, puis 3 + 5 × classes + 4 × retouches : 246 au plus.
#define MOONCLIENT_STYLE_LAYER_ENTRY_HEAD 10
#define MOONCLIENT_STYLE_LAYER_ADJUST_BYTES 5
#define MOONCLIENT_STYLE_LAYER_ADJUSTS_MAX 13
#define MOONCLIENT_STYLE_LAYER_RAMP_RANKS 8
#define MOONCLIENT_STYLE_LAYER_TAIL_HEAD 3
#define MOONCLIENT_STYLE_LAYER_RETOUCH_BYTES 4
// Les retouches d'une entrée, au plus : ce que l'octet de taille permet.
#define MOONCLIENT_STYLE_LAYER_RETOUCHES_MAX 32
#define MOONCLIENT_STYLE_LAYER_ENTRY_MAX (MOONCLIENT_STYLE_LAYER_ENTRY_HEAD \
	+ (MOONCLIENT_STYLE_LAYER_RAMP_RANKS + MOONCLIENT_STYLE_LAYER_ADJUSTS_MAX) * MOONCLIENT_STYLE_LAYER_ADJUST_BYTES \
	+ MOONCLIENT_STYLE_LAYER_TAIL_HEAD + MOONCLIENT_STYLE_LAYER_RETOUCHES_MAX * MOONCLIENT_STYLE_LAYER_RETOUCH_BYTES)
// Le plus gros CZ accepté : la tête, la peau du visage, quatre suites du corps et
// les huit emplacements, chacun à sa plus grosse entrée, plus la peau (15 octets)
// de quatre corps.
#define MOONCLIENT_STYLE_LAYERS_CZ_MAX 5120
// La charge brute d'un ZC, au plus : un joueur n'est jamais coupé entre deux trames.
#define MOONCLIENT_STYLE_LAYERS_RAW_MAX 16384
// Au-delà, la charge d'un ZC se compresse (zlib).
#define MOONCLIENT_STYLE_LAYERS_ZIP_ABOVE 1024

enum e_moonclient_style_layer : uint8 {
	MOONCLIENT_STYLE_LAYER_HEAD     = 1,
	MOONCLIENT_STYLE_LAYER_HEADGEAR = 2,
	MOONCLIENT_STYLE_LAYER_GARMENT  = 3,
	// La PEAU DU VISAGE : clé 0, profil 1, un seul réglage.
	MOONCLIENT_STYLE_LAYER_SKIN     = 4,
	// La SUITE DU CORPS : les rampes 9 à 12, que la v7 ne porte pas. Clé = la clé
	// du corps de la v7 (opaque ici), profil 3, rangs 0 à 3. Rangée avec le
	// personnage, une par corps au plus MOONCLIENT_STYLE_MAX_VARIANTS, et diffusée
	// toute : le serveur ne sait pas quel corps le client charge.
	MOONCLIENT_STYLE_LAYER_BODY_MORE = 5,
	// La PEAU D'UN CORPS : clé = la clé du corps de la v7 (opaque ici), profil 1,
	// un seul réglage. Rangée avec le personnage, une par corps au plus
	// MOONCLIENT_STYLE_MAX_VARIANTS, et diffusée toute. Un corps sans la sienne prend
	// la peau du visage : c'est le client qui choisit.
	MOONCLIENT_STYLE_LAYER_BODY_SKIN = 6,
	// Le CORPS D'UN COMPAGNON (homoncule, familier) : clé = sa CLASSE, profils 1 ou
	// 2 comme une coiffe. Dans le CZ, il vise le compagnon ACTIF de l'émetteur, que
	// le serveur lit dans la session (un homoncule pour une classe d'homoncule, le
	// familier sinon) ; dans le ZC, il voyage dans le bloc du gid du compagnon.
	MOONCLIENT_STYLE_LAYER_COMPANION = 7,
	// Un EFFET DE CHAPEAU affiche : cle = son numero (`e_hat_effects`), profil 4,
	// un seul reglage, ni reste ni retouche ; l'octet de l'absolu y dit
	// "assombrir". Dans le CZ, il vise l'effet que l'emetteur AFFICHE, et le
	// serveur cherche lui-meme l'objet porte qui le pose ; la teinture appartient
	// a cet exemplaire. Dans le ZC, il voyage dans le bloc du porteur.
	MOONCLIENT_STYLE_LAYER_HAT_EFFECT = 8,
	// CZ seulement : les emplacements d'équipement de l'émetteur.
	MOONCLIENT_STYLE_SLOT_FIRST     = 10,
	MOONCLIENT_STYLE_SLOT_LAST      = 17,
	// L'OISEAU et le CHARIOT du joueur : clé = le numéro du fichier d'image, profils
	// 1 ou 2 comme une coiffe. Rangés avec le personnage, une teinture par image ;
	// dans le CZ, ils visent l'oiseau sorti et le chariot poussé de l'émetteur ;
	// dans le ZC, ils voyagent dans son bloc, celle du sprite porté seulement.
	// Oiseau : 1 faucon (bébé compris), 2 tireur d'élite, 3 chouette du ranger,
	// 4 épervier du Wind Hawk, 5 Gangsi, 6 Death Knight, 7 Dark Collector.
	// Chariot : le type (1 à 13), 14 celui du super novice.
	MOONCLIENT_STYLE_LAYER_FALCON   = 18,
	MOONCLIENT_STYLE_LAYER_CART     = 19,
};

// Une entrée du CZ : retire cette teinture.
#define MOONCLIENT_STYLE_LAYER_FLAG_CLEAR 0x01
// Une entrée, dans les deux sens : la queue du profil mixte suit les réglages.
#define MOONCLIENT_STYLE_LAYER_FLAG_TAIL 0x02
// CZ : retire d'abord les teintures du PERSONNAGE (tête et peau). Celles des objets
// leur appartiennent, et ne se retirent qu'une à une.
#define MOONCLIENT_STYLE_LAYERS_CLEAR_CHARACTER 0x01
// ZC : la charge est compressée par zlib.
#define MOONCLIENT_STYLE_LAYERS_ZIPPED 0x01

// CZ : le joueur valide ses teintures de calques, en UNE trame. Variable, au plus
// MOONCLIENT_STYLE_LAYERS_CZ_MAX octets.
// Layout: [type:2][len:2][drapeaux:1][nombre:1] puis nombre × entrée.
// 🔴 Tout ou rien : une entrée refusée fait refuser la trame, et le verdict le dit.
struct PACKET_CZ_MOONCLIENT_STYLE_LAYERS {
	int16 packetType;
	int16 packetLength;
	uint8 flags;
	uint8 count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONCLIENT_STYLE_LAYERS, 0x0f5e);

// ZC : les teintures que les joueurs AFFICHENT. Variable.
// Layout: [type:2][len:2][drapeaux:1][taille_brute:2] puis la charge.
//   charge : suite de blocs [gid:4][nombre:1][entrées...]. Un bloc REDÉFINIT
//            toutes les teintures de calques de son gid ; un bloc vide les efface.
//   Au-delà de MOONCLIENT_STYLE_LAYERS_ZIP_ABOVE octets, la charge est compressée
//   et `taille_brute` dit ce qu'elle donne, à l'octet près.
// 🔴 Rien que ce qui est AFFICHÉ : jamais la teinture d'un objet rangé.
struct PACKET_ZC_MOONCLIENT_STYLE_LAYERS {
	int16 packetType;
	int16 packetLength;
	uint8 flags;
	uint16 raw_size;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONCLIENT_STYLE_LAYERS, 0x0f5f);

enum e_moonclient_style_subject : uint8 {
	MOONCLIENT_STYLE_SUBJECT_BODY    = 0, ///< la recette v7 (CZ 0x0F26)
	MOONCLIENT_STYLE_SUBJECT_LAYERS  = 1, ///< les teintures de calques (CZ 0x0F5E)
	MOONCLIENT_STYLE_SUBJECT_ATELIER = 2, ///< l'atelier du styliste s'ouvre ou se ferme
};

enum e_moonclient_style_result : uint8 {
	MOONCLIENT_STYLE_ACCEPTED    = 0,
	MOONCLIENT_STYLE_SAME        = 1, ///< renvoi identique : rien à faire
	MOONCLIENT_STYLE_TOO_SOON    = 2, ///< `wait_ms` dit quand revenir
	MOONCLIENT_STYLE_MALFORMED   = 3, ///< version, profil, longueurs, drapeaux
	MOONCLIENT_STYLE_CAP         = 4, ///< trop d'entrées ou trop d'octets
	MOONCLIENT_STYLE_KEY         = 5, ///< calque inconnu, clé nulle ou hors bornes, doublon
	MOONCLIENT_STYLE_NO_ATELIER  = 6, ///< une teinture d'objet hors de l'atelier du styliste
	MOONCLIENT_STYLE_NOT_WORN    = 7, ///< l'objet n'est pas porté à cet emplacement
	MOONCLIENT_STYLE_BUSY        = 8, ///< mort, échange, boutique, storage, dialogue
	MOONCLIENT_STYLE_UNAVAILABLE = 9, ///< le serveur ne peut ni lire ni écrire
};

// L'atelier, sous MOONCLIENT_STYLE_SUBJECT_ATELIER : fermé ou ouvert.
#define MOONCLIENT_STYLE_ATELIER_CLOSED 0
#define MOONCLIENT_STYLE_ATELIER_OPEN 1

// ZC : le verdict d'une validation, ou l'état de l'atelier. Fixe 12.
// Layout: [type:2][len:2][objet:1][résultat:1][attente_ms:2][détail:4]
//   détail : corps = la clé du corps évincé (0 si aucun) ; calques = 0 ;
//            atelier = le délai qui lui reste, en millisecondes.
// À la seule session qui a envoyé la demande, et qui a le bit.
struct PACKET_ZC_MOONCLIENT_STYLE_VERDICT {
	int16 packetType;
	int16 packetLength;
	uint8 subject;
	uint8 result;
	uint16 wait_ms;
	uint32 detail;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONCLIENT_STYLE_VERDICT, 0x0f60);

// ── [Stingor] Les tenues de moonclient : code court et garde-robe (0x0F61, 0x0F62)
//
// Une TENUE est le corps et les calques d'un joueur, d'un seul tenant. Elle se
// partage par un CODE COURT que le serveur attribue (huit caractères), et se
// range dans la GARDE-ROBE du compte, que tous ses personnages relisent. Voir
// style_outfits.cpp, et dans moonclient docs/couleurs-du-personnage/.
//
// 🔴 UNE TENUE N'ÉCRIT RIEN SUR UN PERSONNAGE. Elle n'est qu'une proposition que
// l'éditeur du client montre ; le joueur la valide ensuite par 0x0F26 et 0x0F5E,
// avec toutes leurs gardes (atelier du styliste compris pour un objet).
//
// 🔴 RIEN D'UN AUTRE JOUEUR NE SE MODIFIE : un code publié est immuable, et la
// garde-robe se désigne par l'account_id de la session émettrice, jamais par un
// identifiant lu du client.
//
// UNE TENUE (opaque pour le reste du serveur, jugée sur sa structure) :
//   [version:1][corps:1][repli:4]
//   puis corps × [clé:4][palette:2][palette_cheveux:2][coupe:2][réglages:40]
//   puis [nombre:1] et nombre × entrée de calque, à la forme du ZC 0x0F5F
//   (calques 1 à 5, clé affichée, aucun drapeau).
//   repli : la clé du corps principal, 0 ou l'une des clés données.
#define MOONCLIENT_OUTFIT_VERSION 1
#define MOONCLIENT_OUTFIT_HEAD 6
#define MOONCLIENT_OUTFIT_BODY_BYTES (10 + MOONCLIENT_STYLE_ADJUST_BYTES)
#define MOONCLIENT_OUTFIT_ENTRIES_MAX 12
#define MOONCLIENT_OUTFIT_BYTES_MAX 1024
// Un code : huit caractères pris dans un alphabet sans ambiguïté (ni 0/O, ni 1/I/L).
#define MOONCLIENT_OUTFIT_CODE_LENGTH 8
// Le nom d'un rangement de garde-robe, en octets UTF-8.
#define MOONCLIENT_OUTFIT_NAME_MAX 24
// Les rangements de la garde-robe d'un compte, numérotés 0 à N-1.
#define MOONCLIENT_WARDROBE_SLOTS 16

enum e_moonclient_outfit_action : uint8 {
	MOONCLIENT_OUTFIT_PUBLISH        = 1, ///< la tenue jointe reçoit un code
	MOONCLIENT_OUTFIT_FETCH          = 2, ///< la tenue de ce code
	MOONCLIENT_OUTFIT_WARDROBE_LIST  = 3, ///< toute la garde-robe du compte
	MOONCLIENT_OUTFIT_WARDROBE_STORE = 4, ///< range la tenue jointe sous ce rangement et ce nom
	MOONCLIENT_OUTFIT_WARDROBE_CLEAR = 5, ///< vide ce rangement
};

// Le résultat : ceux de e_moonclient_style_result (0 accepté, 2 trop tôt,
// 3 structure, 4 plafond, 8 état interdit, 9 indisponible), plus :
#define MOONCLIENT_OUTFIT_UNKNOWN_CODE 10 ///< aucun code ne s'écrit ainsi
#define MOONCLIENT_OUTFIT_EMPTY_SLOT 11   ///< ce rangement est déjà vide

// CZ : une demande de tenue. Variable, au plus
// sizeof(PACKET_CZ_MOONCLIENT_OUTFIT) + MOONCLIENT_OUTFIT_NAME_MAX + MOONCLIENT_OUTFIT_BYTES_MAX.
// Layout: [type:2][len:2][action:1][rangement:1][code:8][nom_len:1] puis le nom,
//         puis la tenue (PUBLISH, WARDROBE_STORE).
//   rangement : WARDROBE_STORE et WARDROBE_CLEAR seulement ; nul ailleurs.
//   code      : FETCH seulement ; nul ailleurs.
//   nom       : WARDROBE_STORE seulement ; vide ailleurs. Aucun octet de contrôle.
// 🔴 Tout champ inutile à l'action doit être nul : une demande qui en porte est
// refusée, plutôt que lue d'une façon qu'un client plus récent ne voulait pas.
struct PACKET_CZ_MOONCLIENT_OUTFIT {
	int16 packetType;
	int16 packetLength;
	uint8 action;
	uint8 slot;
	char code[MOONCLIENT_OUTFIT_CODE_LENGTH];
	uint8 name_length;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONCLIENT_OUTFIT, 0x0f61);

// ZC : la réponse, à la seule session qui a demandé. Variable.
// Layout: [type:2][len:2][action:1][résultat:1][attente_ms:2][rangement:1][code:8]
//         puis la charge :
//   PUBLISH       : rien ; `code` est celui de la tenue (le même pour la même tenue).
//   FETCH         : la tenue du code.
//   WARDROBE_LIST : [nombre:1] puis nombre × [rangement:1][nom_len:1][nom]
//                   [tenue_len:2][tenue]. Suit aussi chaque STORE et CLEAR acceptés.
struct PACKET_ZC_MOONCLIENT_OUTFIT {
	int16 packetType;
	int16 packetLength;
	uint8 action;
	uint8 result;
	uint16 wait_ms;
	uint8 slot;
	char code[MOONCLIENT_OUTFIT_CODE_LENGTH];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONCLIENT_OUTFIT, 0x0f62);

// ── [Stingor] Les styles hors de vue de moonclient (0x0F63, 0x0F64) ────────────
//
// La guilde, le groupe et la liste d'amis dessinent la tête d'un membre connecté
// mais absent de la carte : le client demande ses styles par char_id, et le
// serveur rend le même contenu qu'à un joueur en vue (v7 du 0x0F27, bloc du
// 0x0F5F), plus l'apparence de la tête. Voir style_absent.cpp, et dans moonclient
// docs/couleurs-du-personnage/conception.md (lot L13) et l'ADR 0147.
//
// 🔴 LE SERVEUR CHOISIT QUI : il relit la guilde, le groupe et les amis de la
// session, et rend l'état 0 à tout autre char_id, comme à un membre hors ligne ou
// caché.
#define MOONCLIENT_STYLE_ABSENT_IDS_MAX 16
// L'apparence d'un bloc à l'état 1 : métier, sexe, coupe, couleur.
#define MOONCLIENT_STYLE_ABSENT_LOOK_BYTES 7
// Un corps de la v7 dans un bloc : l'entrée du 0x0F27 sans son gid.
#define MOONCLIENT_STYLE_ABSENT_BODY_BYTES (sizeof(PACKET_MOONCLIENT_STYLE_ENTRY) - 4)

enum e_moonclient_style_absent_state : uint8 {
	// Rien à montrer : hors ligne, hors des listes de la session, ou caché.
	MOONCLIENT_STYLE_ABSENT_NOTHING = 0,
	// L'apparence, la v7 et les calques suivent.
	MOONCLIENT_STYLE_ABSENT_SHOWN   = 1,
};

// CZ : les styles de ces personnages. Variable, exactement 5 + 4 × count.
// Layout: [type:2][len:2][count:1] puis count × [char_id:4]
//   count : de 1 à MOONCLIENT_STYLE_ABSENT_IDS_MAX, ni zéro ni doublon.
struct PACKET_CZ_MOONCLIENT_STYLE_ABSENT {
	int16 packetType;
	int16 packetLength;
	uint8 count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONCLIENT_STYLE_ABSENT, 0x0f63);

// ZC : la réponse, à la seule session qui a demandé. Variable.
// Layout: [type:2][len:2][résultat:1][attente_ms:2][drapeaux:1][taille_brute:2]
//         puis la charge.
//   résultat : ceux de e_moonclient_style_result (0 servi, 2 trop tôt, 3 structure,
//              4 plafond d'octets) ; hors du 0, la charge est vide.
//   drapeaux : MOONCLIENT_STYLE_LAYERS_ZIPPED, au-delà de MOONCLIENT_STYLE_LAYERS_ZIP_ABOVE.
//   charge   : un bloc par char_id demandé, dans l'ordre de la demande, jamais
//              coupé entre deux trames de MOONCLIENT_STYLE_LAYERS_RAW_MAX au plus :
//     [char_id:4][état:1]
//     état 1 : [métier:2][sexe:1][coupe:2][couleur:2]
//              [corps:1] puis corps × [version:1][drapeaux:1][clé:4][palette:2]
//                                      [palette_cheveux:2][coupe:2][réglages:40]
//              [nombre:1] puis nombre × entrée de calque, à la forme du ZC 0x0F5F.
// 🔴 Rien que ce qu'un joueur en vue recevrait : jamais la teinture d'un objet rangé.
struct PACKET_ZC_MOONCLIENT_STYLE_ABSENT {
	int16 packetType;
	int16 packetLength;
	uint8 result;
	uint16 wait_ms;
	uint8 flags;
	uint16 raw_size;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONCLIENT_STYLE_ABSENT, 0x0f64);


// ── [Stingor] Album de cartes (ZC 0x0F33, CZ 0x0F34) ────────────────────────
//
// L'album est un conteneur de cartes qui vit HORS du système de storage : une
// carte n'ayant aucun état d'instance, le couple (nameid, amount) la décrit
// entièrement, et le conteneur devient une table SQL écrite par le map-server.
// C'est ce qui l'affranchit du plafond de 600 slots — et des 850 qui sont le
// maximum absolu de la sérialisation char<->map. Cf. src/map/card_album.hpp.
//
// 🔴 La règle : la PREMIÈRE copie d'une carte est SACRIFIÉE et débloque
// définitivement son emplacement ; les suivantes s'y empilent et restent
// retirables. Un emplacement débloqué à réserve vide est un état NORMAL, d'où le
// bit `flags` ci-dessous : `amount == 0` ne dit pas si l'emplacement est ouvert.
//
// ZC : l'état COMPLET, jamais paginé.
// Layout: [type:2][len:2][result:1][count:2] puis count × CARD_ALBUM_ENTRY
//
// Le paquet porte TOUTES les cartes du jeu, pas seulement celles que le joueur
// possède : le client n'a pas de catalogue fiable, et un seul paquet règle donc
// à la fois le catalogue, la réserve et la vue de complétion. 912 cartes × 12
// octets ≈ 11 Ko, loin des 32767 que peut porter un packetLength int16 (~2700
// entrées) — mais l'émetteur borne quand même, plutôt que de déborder en
// silence si le catalogue enflait.
//
// `result` porte l'issue de la DERNIÈRE commande (e_card_album_result), et vaut
// CARD_ALBUM_OK quand l'état est poussé sans avoir été sollicité.
struct CARD_ALBUM_ENTRY {
	uint32 nameid;  ///< id SERVEUR, renvoyé tel quel par CARD_ALBUM_CMD_GET
	int32 amount;  ///< copies en réserve ; 0 est légitime sur un emplacement ouvert
	uint8  flags;   ///< bit 0 : emplacement DÉBLOQUÉ. Sinon la carte n'est que cataloguée.
	uint32 equip;   ///< masque d'emplacement CIBLE (ARMOR, HAND_R…) : le client n'a
	                ///< pas d'item_db, c'est la seule façon de filtrer par slot.
	uint8  boss;    ///< e_mob_bosstype du monstre le plus coriace qui lâche cette
	                ///< carte (0 aucun, 1 mini-boss, 2 MVP). Le client n'a pas
	                ///< plus de mob_db que d'item_db.
} __attribute__((packed));

struct PACKET_ZC_MOONLIGHT_CARD_ALBUM {
	int16  packetType;
	int16  packetLength;
	uint8  result;
	uint16 count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_CARD_ALBUM, 0x0f33);

// CZ : les commandes de l'album. `arg` est un index d'inventaire pour SACRIFIER
// et DÉPOSER, un nameid SERVEUR pour RETIRER — deux espaces d'identifiants
// distincts qu'il ne faut jamais confondre, d'où le champ générique et le
// commentaire plutôt que deux champs dont un serait toujours mort.
// Layout: [type:2][len:2][cmd:1][arg:4][amount:2]
struct PACKET_CZ_MOONLIGHT_CARD_ALBUM_CMD {
	int16  packetType;
	int16  packetLength;
	uint8  cmd;     ///< e_card_album_cmd
	uint32 arg;
	int32 amount;  ///< ignoré par REFRESH et UNLOCK (qui vaut toujours 1 copie)
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_CARD_ALBUM_CMD, 0x0f34);



// ── [Stingor] Buffs et debuffs d'une entite (CZ 0x0F2C -> ZC 0x0F2D) ────────
//
// Le client RECOIT les changements d'etat des entites en vue (ZC 0x0983, en
// AREA), mais uniquement au moment ou ils COMMENCENT ou FINISSENT. Il n'existe
// aucun paquet vanilla qui donne l'etat COMPLET d'une entite.
//
// 🔴 Le chemin qui semblait le faire n'en fait presque rien. clif_insight ->
// clif_getareachar_unit -> clif_efst_status_change_sub ne lit pas les status
// changes : il lit `sc_display`, que status_change_start ne remplit que pour
// les statuts portant DisplayPc / DisplayNpc. MESURE sur db/pre-re/status.yml :
// 57 sur 599, et pas les bons — ni Blessing, ni Agi Up, ni Endure, ni Kyrie,
// ni meme Poison, Stone ou Freeze.
//
// Consequence : un joueur deja buffe qui entre a l'ecran arrive VIERGE cote
// client. Ce couple comble ce trou-la, et le meme coup celui des membres du
// groupe qu'on ne voit pas du tout (AREA ne sort pas de la vue).
//
// Pas d'abonnement : le client REDEMANDE, comme pour la fenetre de cible. Le
// serveur ne garde aucun etat, donc rien a nettoyer a la deconnexion.
struct PACKET_CZ_MOONLIGHT_REQ_STATUS_LIST {
	int16  packetType;
	int16  packetLength;
	uint32 gid;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_REQ_STATUS_LIST, 0x0f2c);

// Une entree de la reponse. `remain` vaut 0 pour un etat SANS echeance (duree
// infinie) : ce n'est pas « expire », c'est « ne compte pas a rebours ».
struct MOONCLIENT_STATUS_ENTRY {
	uint16 efst;
	uint32 remain;
	uint32 total;
} __attribute__((packed));

// ZC : l'etat COMPLET de l'entite. Longueur variable.
//
//   status : 0 = ok · 1 = introuvable, autre carte ou hors de vue · 2 = refuse
//            (ce joueur n'est pas de mon groupe : voir la gate du handler).
//   count  : nombre d'entrees qui suivent.
//
// 🔴 La reponse REMPLACE ce que le client savait de ce GID. C'est un etat, pas
// une difference : une liste vide veut dire « aucun buff », et c'est une
// information — a ne pas confondre avec le silence d'une entite hors de vue,
// que `status` distingue.
struct PACKET_ZC_MOONLIGHT_STATUS_LIST {
	int16  packetType;
	int16  packetLength;
	uint32 gid;
	uint8  status;
	uint8  count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_STATUS_LIST, 0x0f2d);

// Plafond d'entrees par reponse. Un joueur tres charge depasse rarement la
// vingtaine ; au-dela on tronque plutot que de faire enfler un paquet qui part
// en rafale sur un groupe de 24.
#define MOONCLIENT_STATUS_LIST_MAX 40


// ── 0x0F2E / 0x0F2F : RÉSERVÉS ───────────────────────────────────────────────
// L'apparence des membres du groupe et des amis (CZ_MOONLIGHT_REQ_LOOKS /
// ZC_MOONLIGHT_LOOKS) n'a plus de gestionnaire : moonclient la tient de
// CZ / ZC_MOONCLIENT_STYLE_ABSENT (0x0F63 / 0x0F64). Les deux numéros ne se
// réattribuent pas.



// Type d'entité tel qu'il voyage dans ZC_MOONLIGHT_TARGET_INFO.
enum e_moonclient_target_type : uint8 {
	MOONCLIENT_TARGET_UNKNOWN = 0,
	MOONCLIENT_TARGET_PC      = 1,
	MOONCLIENT_TARGET_MOB     = 2,
	MOONCLIENT_TARGET_NPC     = 3,
	MOONCLIENT_TARGET_HOM     = 4,
	MOONCLIENT_TARGET_MER     = 5,
	MOONCLIENT_TARGET_PET     = 6,
	MOONCLIENT_TARGET_ELEM    = 7,
};

// Bits de `known`.
enum e_moonclient_target_known : uint8 {
	MOONCLIENT_TARGET_KNOWN_HP    = 1,
	MOONCLIENT_TARGET_KNOWN_SP    = 2,
	MOONCLIENT_TARGET_KNOWN_LEVEL = 4,
	MOONCLIENT_TARGET_KNOWN_KIND  = 8,   // race + élément + taille + boss
	// [Stingor] Posé AVEC KNOWN_HP : `hp` est un pourcentage entier (0..100) et
	// `maxhp` vaut MOONCLIENT_TARGET_PERCENT_SCALE. Le rapport hp/maxhp reste juste,
	// donc une jauge se remplit sans rien changer ; seuls les CHIFFRES ne doivent
	// pas s'afficher comme des points de vie.
	MOONCLIENT_TARGET_KNOWN_HP_PERCENT = 16,
};

// [Stingor] L'échelle des PV envoyés en pourcentage (MOONCLIENT_TARGET_KNOWN_HP_PERCENT).
#define MOONCLIENT_TARGET_PERCENT_SCALE 100


// ZC (server -> client): apport des ÉQUIPEMENTS et des CARTES aux stats, compilé
// par status_calc_pc. sd->indexed_bonus.param_equip = apport équipement (copié en
// status.cpp), param_bonus = apport cartes (cf. le split memcpy/memset). Push à
// chaque recalc (équip, level up, login). Le header longueur est CONSERVÉ pour une
// extension future (bonus conditionnels vs race/élément, autocast…) sans nouvel
// opcode. Phase 1 : split des 6 stats primaires (STR..LUK) + ATK/MATK issus de l'équip.
// Bloc FIXE. Suivi en queue de : int16 cond_count, puis cond_count entrées
// PACKET_MOONCLIENT_STAT_COND (bonus conditionnels vs race/élément/taille).
struct PACKET_ZC_MOONLIGHT_STAT_BONUS {
	int16 packetType;
	int16 packetLength;
	int16 param_equip[6];  // STR,AGI,VIT,INT,DEX,LUK — apport ÉQUIPEMENT
	int16 param_bonus[6];  // STR,AGI,VIT,INT,DEX,LUK — apport CARTES
	int32 eatk;            // ATK issu de l'équip (sd->bonus.eatk)
	int32 ematk;           // MATK issu de l'équip (sd->bonus.ematk)
	int32 melee_pct;       // % dégât mêlée non-armé (bonus.short_attack_atk_rate)
	int32 ranged_pct;      // % dégât à distance (bonus.long_attack_atk_rate)
	int32 crit_dmg_pct;    // % dégât critique (bonus.crit_atk_rate)
	int32 hp_add;          // PV max ajoutés par l'équip (bonus.hp)
	int32 sp_add;          // SP max ajoutés par l'équip (bonus.sp)
	int32 aspd_add;        // ASPD plate (bonus.aspd_add)
	int32 vcast_pct;       // temps de cast variable, n/100 (bonus.varcastrate ; <0 = réduction)
	int32 fcast_pct;       // temps de cast fixe (bonus.fixcastrate ; <0 = réduction)
	// --- Lot A : offensif ---
	int32 atk_pct;         // % ATK global (bonus.atk_rate)
	int32 matk_pct;        // % MATK global (sd->matk_rate)
	int32 dmg_ret_melee;   // renvoi de dégâts mêlée % (bonus.short_weapon_damage_return)
	int32 dmg_ret_ranged;  // renvoi de dégâts distance % (bonus.long_weapon_damage_return)
	int32 dmg_ret_magic;   // renvoi de dégâts magique % (bonus.magic_damage_return)
	int32 double_pct;      // chance de double attaque % (bonus.double_rate)
	int32 perfect_hit;     // coup parfait % (bonus.perfect_hit)
	// --- Lot B : survie ---
	int32 hp_pct;          // % PV max (sd->hprate)
	int32 sp_pct;          // % SP max (sd->sprate)
	int32 hp_regen_pct;    // % récup PV naturelle (sd->hprecov_rate)
	int32 sp_regen_pct;    // % récup SP naturelle (sd->sprecov_rate)
	int32 crit_def_pct;    // réduction des critiques reçus % (bonus.crit_def_rate)
	int32 hp_on_kill;      // PV gagnés en tuant (bonus.hp_gain_value)
	int32 sp_on_kill;      // SP gagnés en tuant (bonus.sp_gain_value)
	int32 unbreak_pct;     // chance d'éviter la casse d'équip % (bonus.unbreakable)
	// --- Lot C : utilitaire ---
	int32 pot_hp_pct;      // efficacité potions PV % (bonus.itemhealrate2)
	int32 pot_sp_pct;      // efficacité potions SP % (bonus.itemsphealrate2)
	int32 heal_up_pct;     // puissance de soin donné % (bonus.add_heal_rate)
	int32 delay_pct;       // after-cast delay % (bonus.delayrate ; <0 = réduction)
	int32 add_vcast_ms;    // cast variable en ms (bonus.add_varcast)
	int32 add_fcast_ms;    // cast fixe en ms (bonus.add_fixcast)
	int32 steal_pct;       // taux de vol % (bonus.add_steal_rate)
	// --- Lot E : réduction de dégâts par type d'attaque + splash ---
	int32 def_melee_pct;   // réduc. dégâts mêlée reçus % (bonus.near_attack_def_rate)
	int32 def_ranged_pct;  // réduc. dégâts distance reçus % (bonus.long_attack_def_rate)
	int32 def_magic_pct;   // réduc. dégâts magiques reçus % (bonus.magic_def_rate)
	int32 def_misc_pct;    // réduc. dégâts divers reçus % (bonus.misc_def_rate)
	int32 splash;          // portée de splash, en cases (bonus.splash_range)
	int32 splash_add;      // portée de splash additionnelle (bonus.splash_add_range)
	// --- Lot F : vol de vie à l'attaque ---
	int32 hp_drain_pct;    // % de PV volés à l'attaque (right_weapon.hp_drain_rate.per)
	int32 sp_drain_pct;    // % de SP volés à l'attaque (right_weapon.sp_drain_rate.per)
	// --- Lot G : très niche ---
	int32 break_weapon_pct; // chance de casser l'arme de la cible % (bonus.break_weapon_rate)
	int32 break_armor_pct;  // chance de casser l'armure de la cible % (bonus.break_armor_rate)
	int32 zeny_bonus_pct;   // bonus de Zeny sur les monstres % (bonus.get_zeny_rate)
	int32 classchange_pct;  // chance de transformer la cible % (bonus.classchange)
	int32 dmg_ret_reduce;   // réduction des dégâts renvoyés subis % (bonus.reduce_damage_return)
	int32 magic_hp_gain;    // PV gagnés en lançant un sort (bonus.magic_hp_gain_value)
	int32 magic_sp_gain;    // SP gagnés en lançant un sort (bonus.magic_sp_gain_value)
	// --- part du RAFFINAGE dans l'ATK/DEF (pour l'affichage « dont X du refine ») ---
	int32 refine_atk;       // ATK issu du refine+grade de l'arme (base_status.rhw.atk2 + lhw.atk2)
	int32 refine_def;       // DEF issue du refine des armures (bonus.refine_def)
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_STAT_BONUS, 0x0f10);

// Une entrée conditionnelle : (code de catégorie, index élément/race/taille, valeur %).
// Le client mappe (code, idx) -> libellé (cf. character_sheet.cc, tables de noms).
struct PACKET_MOONCLIENT_STAT_COND {
	uint16 code;   // e_moonclient_stat_cond
	int16  idx;    // ELE_* / RC_* / SZ_* selon le code
	int32  value;  // magnitude en %
} __attribute__((packed));

// Codes de catégorie des bonus conditionnels. MIROIR côté client (character_sheet.cc).
enum e_moonclient_stat_cond : uint16 {
	BSC_SUB_ELE  = 1,  // résistance % vs élément reçu   (indexed_bonus.subele[ELE])
	BSC_SUB_RACE = 2,  // résistance % vs race           (indexed_bonus.subrace[RC])
	BSC_SUB_SIZE = 3,  // résistance % vs taille          (indexed_bonus.subsize[SZ])
	BSC_ADD_ELE  = 4,  // +% dégâts vs élément cible      (right_weapon.addele[ELE])
	BSC_ADD_RACE = 5,  // +% dégâts vs race               (right_weapon.addrace[RC])
	BSC_ADD_SIZE = 6,  // +% dégâts vs taille             (right_weapon.addsize[SZ])
	BSC_MADD_ELE  = 7,  // +% dégâts MAGIQUES vs élément  (indexed_bonus.magic_addele[ELE])
	BSC_MADD_RACE = 8,  // +% dégâts MAGIQUES vs race     (indexed_bonus.magic_addrace[RC])
	BSC_MADD_SIZE = 9,  // +% dégâts MAGIQUES vs taille   (indexed_bonus.magic_addsize[SZ])
	BSC_CRIT_RACE = 10, // +crit vs race                  (indexed_bonus.critaddrace[RC])
	BSC_IGN_DEF_RACE  = 11, // ignore DEF vs race %       (indexed_bonus.ignore_def_by_race[RC])
	BSC_IGN_MDEF_RACE = 12, // ignore MDEF vs race %      (indexed_bonus.ignore_mdef_by_race[RC])
	BSC_SUBDEF_ELE = 13, // résist. selon l'élément d'arme ennemie (indexed_bonus.subdefele[ELE])
	BSC_SUB_CLASS  = 14, // réduc. dégâts vs classe (Normal/Boss/…)  (indexed_bonus.subclass[CLASS])
	BSC_SUB_RACE2  = 15, // réduc. dégâts vs groupe de monstres RC2  (indexed_bonus.subrace2[RC2])
	BSC_EXP_RACE   = 16, // +% EXP vs race   (indexed_bonus.expaddrace[RC])
	BSC_EXP_CLASS  = 17, // +% EXP vs classe (indexed_bonus.expaddclass[CLASS])
	BSC_DROP_RACE  = 18, // +% drop vs race   (indexed_bonus.dropaddrace[RC])
	BSC_DROP_CLASS = 19, // +% drop vs classe (indexed_bonus.dropaddclass[CLASS])
	// --- très niche (value = taux %) ---
	BSC_DEFSET_RACE  = 20, // chance de fixer la DEF de la cible (def_set_race[RC].rate)
	BSC_MDEFSET_RACE = 21, // chance de fixer la MDEF de la cible (mdef_set_race[RC].rate)
	BSC_HPVANISH_RACE = 22, // % de PV retirés à la cible (hp_vanish_race[RC].per)
	BSC_SPVANISH_RACE = 23, // % de SP retirés à la cible (sp_vanish_race[RC].per)
	BSC_COMA_RACE    = 24, // chance de coma vs race   (indexed_bonus.coma_race[RC])
	BSC_COMA_CLASS   = 25, // chance de coma vs classe (indexed_bonus.coma_class[CLASS])
	BSC_IGN_RES_RACE  = 26, // ignore RES vs race  (indexed_bonus.ignore_res_by_race[RC])
	BSC_IGN_MRES_RACE = 27, // ignore MRES vs race (indexed_bonus.ignore_mres_by_race[RC])
	BSC_MADD_RACE2    = 28, // +% dégâts magiques vs groupe RC2 (indexed_bonus.magic_addrace2[RC2])
	BSC_IGN_MDEF_RACE2 = 29, // ignore MDEF vs groupe RC2 (indexed_bonus.ignore_mdef_by_race2[RC2])
	BSC_SP_GAIN_RACE  = 30, // SP gagnés en tuant une race (indexed_bonus.sp_gain_race[RC])
	BSC_IGN_DEF_CLASS  = 31, // ignore DEF vs classe %  (ignore_def_by_class[CLASS] ; bitmask bonus1 → 100)
	BSC_IGN_MDEF_CLASS = 32, // ignore MDEF vs classe % (ignore_mdef_by_class[CLASS] ; bitmask bonus1 → 100)
};

// Une entrée conditionnelle liée à un SKILL (tuple enrichi : id + niveau). Le client
// résout le nom via GetSkillName(id). Liste SÉPARÉE des conditionnels indexés.
struct PACKET_MOONCLIENT_STAT_SKILL {
	uint16 code;      // e_moonclient_stat_skill
	uint16 skill_id;  // id du skill OU EFST (addeff/reseff), résolu en nom côté client
	int16  lv;        // niveau du skill casté (autospell) ; 0 sinon
	int32  value;     // taux / +% / réduc. % selon le code
	uint16 aux;       // skill déclencheur (autospell3 on-skill) ; 0 sinon
} __attribute__((packed));

// Codes des bonus liés à un skill. MIROIR côté client (character_sheet.cc).
enum e_moonclient_stat_skill : uint16 {
	BSK_AUTOSPELL     = 1,  // autocast à l'attaque  (sd->autospell)
	BSK_AUTOSPELL_HIT = 2,  // autocast quand touché (sd->autospell2)
	BSK_SKILLATK      = 3,  // +% dégâts sur un skill (sd->skillatk : s_item_bonus{id,val})
	// Pour ADDEFF/RESEFF, skill_id porte un EFST (status_db.getIcon(sc)) ; le client
	// résout le nom via GetStateIconDescript. rate en 1/100 % (10000 = 100%).
	BSK_ADDEFF     = 4,  // inflige un statut à la cible en attaquant (sd->addeff)
	BSK_ADDEFF_HIT = 5,  // inflige un statut à l'attaquant quand touché (sd->addeff_atked)
	BSK_RESEFF     = 6,  // résistance à un statut (sd->reseff : s_item_bonus{sc,val})
	BSK_SUBSKILL   = 7,  // réduction de dégâts d'un skill (sd->subskill : s_item_bonus{id,val})
	BSK_AUTOSPELL_SKILL = 8, // autocast en lançant un skill (sd->autospell3 ; aux=déclencheur)
	// --- modificateurs par-skill (s_item_bonus{id=skill,val}) ---
	BSK_SKILL_SPRATE    = 9,  // coût SP du skill %  (sd->skillusesprate)
	BSK_SKILL_SPCOST    = 10, // coût SP du skill plat (sd->skillusesp)
	BSK_SKILL_VCASTRATE = 11, // cast variable du skill % (sd->skillcastrate)
	BSK_SKILL_FCASTRATE = 12, // cast fixe du skill %     (sd->skillfixcastrate)
	BSK_SKILL_VCAST     = 13, // cast variable du skill ms (sd->skillvarcast)
	BSK_SKILL_FCAST     = 14, // cast fixe du skill ms     (sd->skillfixcast)
	BSK_SKILL_COOLDOWN  = 15, // cooldown du skill ms      (sd->skillcooldown)
	BSK_SKILL_DELAY     = 16, // after-cast delay du skill % (sd->skilldelay)
	BSK_SKILL_HEAL      = 17, // soin donné par le skill % (sd->skillheal)
	BSK_SKILL_HEAL2     = 18, // soin reçu du skill %      (sd->skillheal2)
	BSK_SKILL_BLOWN     = 19, // knockback du skill, cases (sd->skillblown)
};

// Une entrée liée à un ITEM (nameid uint32, trop large pour le tuple skill). Le client
// résout le nom via le DB item. Liste SÉPARÉE.
struct PACKET_MOONCLIENT_STAT_ITEM {
	uint16 code;    // e_moonclient_stat_item
	uint32 nameid;  // id d'item (résolu en nom côté client)
	int32  rate;    // taux (add_drop : 1~10000 => /100 = %)
} __attribute__((packed));

// Codes des bonus liés à un item. MIROIR côté client (character_sheet.cc).
enum e_moonclient_stat_item : uint16 {
	BSI_ADD_DROP       = 1,  // bonus de drop d'un item précis (sd->add_drop, nameid)
	BSI_ADD_DROP_GROUP = 2,  // bonus de drop d'un GROUPE d'items (sd->add_drop, group ; nameid porte le group id)
};

// CZ (client -> server): demande le SCRIPT BRUT + les COMBOS d'un item. Fixe 8.
// Layout: [packetType:2][packetLength:2][id:4].
struct PACKET_CZ_MOONLIGHT_REQ_ITEMSCRIPT {
	int16  packetType;
	int16  packetLength;
	uint32 id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_REQ_ITEMSCRIPT, 0x0f11);

// ZC (server -> client): scripts source + combos d'un item, pour les onglets
// « Script » et « Combos » de la description enrichie. VARIABLE.
// Header: [packetType:2][packetLength:2][id:4][status:1]
//   status : 0 = ok, 1 = item introuvable (payload vide au-delà du header).
// Puis, si status==0 :
//   -- scripts (chaînes préfixées longueur 16 bits, sans NUL) --
//     [script_len:2][script:script_len]
//     [equip_len:2][equip:equip_len]
//     [unequip_len:2][unequip:unequip_len]
//   -- combos --
//     [combo_count:1] puis combo_count fois :
//       [member_count:1] puis member_count fois : [member_id:4][namelen:1][name]
//       [script_len:2][script:script_len]
// Les textes sont émis manuellement au WFIFO ; packetLength est écrit en dernier.
struct PACKET_ZC_MOONLIGHT_ITEMSCRIPT {
	int16  packetType;
	int16  packetLength;
	uint32 id;
	uint8  status;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ITEMSCRIPT, 0x0f12);

// CZ (client -> server): rapport de bug joueur, CONTEXTUEL. VARIABLE.
// Layout: [packetType:2][packetLength:2][category:1][ctx_len:2][ctx:ctx_len][message: reste]
//   category : 0=générique 1=item 2=skill 3=npc 4=quête 5=style 6=navigation
//              (e_bug_report_category)
//   ctx      : JSON de contexte machine, ex. {"item_id":501,"refine":7} (stocké verbatim)
//   message  : texte libre UTF-8 du joueur (borné VARCHAR(512) côté DB)
// L'IDENTITÉ (compte/perso), la MAP et la POSITION sont ajoutées côté serveur
// depuis la session — jamais lues depuis le paquet.
struct PACKET_CZ_MOONLIGHT_BUG_REPORT {
	int16  packetType;
	int16  packetLength;
	uint8  category;
	uint16 ctx_len;
	// suivi de ctx[ctx_len] puis message[] jusqu'à packetLength.
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_BUG_REPORT, 0x0f13);

// ZC (server -> client): accusé de réception du rapport de bug. Fixe 5.
// Layout: [packetType:2][packetLength:2][status:1]
//   status : 0 = enregistré, 1 = rate-limité (trop rapide), 2 = erreur/vide.
struct PACKET_ZC_MOONLIGHT_BUG_REPORT_ACK {
	int16 packetType;
	int16 packetLength;
	uint8 status;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_BUG_REPORT_ACK, 0x0f14);

// CZ (client -> server): invoquer/basculer un compagnon (chariot / peco / faucon)
// DEPUIS la feuille de perso, sans passer par la NPC Kafra. Fixe 7.
// Layout: [packetType:2][packetLength:2][kind:1][action:1][arg:1]
//   kind   : e_moonclient_companion_kind (0=cart 1=peco/riding 2=falcon)
//   action : e_moonclient_companion_action (0=off 1=on 2=deco-cart)
//   arg    : type de décoration/cart pour action=deco (cart), sinon type "on" souhaité (cart) / ignoré
// Le serveur re-valide TOUJOURS le skill requis (pc_setcart/riding/falcon le font ;
// la déco vérifie MC_CHANGECART + le palier de niveau). On ne fait jamais confiance au client.
enum e_moonclient_companion_kind : uint8 {
	BGCOMP_CART   = 0,
	BGCOMP_PECO   = 1,  // KN_RIDING
	BGCOMP_FALCON = 2,  // HT_FALCON
};
enum e_moonclient_companion_action : uint8 {
	BGCOMP_OFF  = 0,
	BGCOMP_ON   = 1,
	BGCOMP_DECO = 2,  // cart : changer la décoration (arg = type)
};
struct PACKET_CZ_MOONLIGHT_COMPANION {
	int16 packetType;
	int16 packetLength;
	uint8 kind;
	uint8 action;
	uint8 arg;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_COMPANION, 0x0f15);

// ZC (server -> client) SELF: état des compagnons (niveaux de skills + états actifs),
// poussé au login vérifié et à chaque changement (pc_setcart/riding/falcon). Fixe.
// La feuille de perso l'utilise pour AFFICHER/gater les cases sans lire côté client
// des IDs de skills ni le bitmask option (cassé pour le cart sous NEW_CARTS).
struct PACKET_ZC_MOONLIGHT_COMPANION_STATE {
	int16 packetType;
	int16 packetLength;
	uint8 pushcart_lv;    // MC_PUSHCART   (0 = non appris -> pas de case cart)
	uint8 changecart_lv;  // MC_CHANGECART (0 = non appris -> pas de déco)
	uint8 riding_lv;      // KN_RIDING     (0 = non appris -> pas de case peco)
	uint8 falcon_lv;      // HT_FALCON     (0 = non appris -> pas de case faucon)
	uint8 cart_active;    // type de cart courant (0 = aucun, 1..MAX_CARTS)
	uint8 riding_active;  // 1 = sur peco/monture
	uint8 falcon_active;  // 1 = faucon présent
	uint8 cart_deco_max;  // type de déco max autorisé par le niveau de base (cycle client)
	// Ids AEGIS des skills (= enum e_skill, identiques côté client) pour charger l'ICÔNE
	// de la case sans hardcoder d'id côté client (cf. principe « ne jamais hardcoder »).
	uint16 pushcart_id;   // MC_PUSHCART
	uint16 riding_id;     // KN_RIDING
	uint16 falcon_id;     // HT_FALCON
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_COMPANION_STATE, 0x0f16);

// ZC (server -> client) SELF: table itemId(client) -> ordinal de hat effect
// (e_hat_effects), poussée au login vérifié. Permet au client de PRÉVISUALISER les
// costumes SANS viewid (cashshop / description) sans les équiper : le hat effect est
// une donnée de SCRIPT d'item (hateffect HAT_EF_x), invisible côté client autrement.
// Statique (dérivée des scripts item_db au 1er envoi, mise en cache) donc identique
// pour tous les joueurs. VARIABLE.
// Layout: [packetType:2][packetLength:2][count:2] puis count × { itemId:4, ordinal:2 }.
struct PACKET_ZC_MOONLIGHT_HATEFFECT_MAP {
	int16  packetType;
	int16  packetLength;
	int16  count;
	// suivi de count × { uint32 itemId; int16 ordinal; }
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_HATEFFECT_MAP, 0x0f17);

// [Stingor] ZC_MOONLIGHT_FLOOR_ITEM (0x0F89) — ce qui décore le nom d'un objet
// au sol : son affinage, son grade et ses cartes, que ni ZC_ITEM_FALL_ENTRY ni
// ZC_ITEM_ENTRY ne portent. Elle PRÉCÈDE l'une de ces deux trames, en sidecar
// (cf. clif_sidecar), et décrit l'objet `itemAid` qu'elle annonce ; le client
// l'abandonne si la trame suivante n'est pas celle de cet objet.
//
// Ne part que pour un objet qui a quelque chose à montrer : affinage, grade ou
// carte. `itemType` répète celui de la chute, parce que ZC_ITEM_ENTRY ne le
// porte pas et que c'est lui qui décide si le nom se décore.
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES : un client qui ne connaît pas l'opcode
// vide son tampon.
//
// Layout : [packetType:2][packetLength:2][itemAid:4][itemType:2][refine:1]
//          [grade:1][card:4 × 4], 28 octets.
struct PACKET_ZC_MOONLIGHT_FLOOR_ITEM {
	int16 packetType;
	int16 packetLength;
	uint32 itemAid;
	uint16 itemType;
	uint8 refine;
	uint8 grade;
	struct EQUIPSLOTINFO slot;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_FLOOR_ITEM, 0x0f89);

// [Stingor] LE TEMPS D'UNE CARTE ET SES TRACES (ground_memory.hpp), que moonclient
// peint au sol. Le client voit lui-même ce qui se passe devant lui : ces deux trames
// lui disent ce qui a précédé.
//
// 🔴 NE PARTENT QU'AUX SESSIONS VÉRIFIÉES : un client qui ne connaît pas l'opcode
// vide son tampon.
//
// ZC_MOONLIGHT_WEATHER (0x0F8A), à l'arrivée sur une carte où il neige ou pleut.
//   snowMs, rainMs : depuis combien de temps ; 0 : il ne le fait pas.
// Layout : [packetType:2][packetLength:2][snowMs:4][rainMs:4], 12 octets.
struct PACKET_ZC_MOONLIGHT_WEATHER {
	int16 packetType;
	int16 packetLength;
	uint32 snowMs;
	uint32 rainMs;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_WEATHER, 0x0f8a);

enum e_moonlight_ground_mark : uint8 {
	MOONLIGHT_GROUND_MARK_STEP = 0,   ///< un pas ; `what` : le corps qui l'a fait
	MOONLIGHT_GROUND_MARK_AIMED = 1,  ///< un sort posé sur la case ; `what` : la compétence
	MOONLIGHT_GROUND_MARK_STRUCK = 2, ///< un sort qui a frappé sur la case ; `what` : la compétence
};

// ZC_MOONLIGHT_GROUND_MARKS (0x0F8B), à l'arrivée, puis quand le joueur s'approche.
//   ageDs : l'âge, en dixièmes de seconde.
//   dir   : la direction d'un pas (enum directions), 0 pour un sort.
// Layout : [packetType:2][packetLength:2] puis N x [x:2][y:2][ageDs:2][kind:1]
//          [dir:1][what:2], 10 octets. Une longue liste part en plusieurs trames.
struct PACKET_ZC_MOONLIGHT_GROUND_MARKS_sub {
	int16 x;
	int16 y;
	uint16 ageDs;
	uint8 kind;
	uint8 dir;
	uint16 what;
} __attribute__((packed));

struct PACKET_ZC_MOONLIGHT_GROUND_MARKS {
	int16 packetType;
	int16 packetLength;
	struct PACKET_ZC_MOONLIGHT_GROUND_MARKS_sub entries[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_GROUND_MARKS, 0x0f8b);

// [Stingor] La fiche de compte d'un joueur, pour la fenêtre du staff de
// moonclient (CZ 0x0F8C -> ZC 0x0F8D) : le compte Moonlight (le membre du
// forum) qui possède un compte de jeu, son e-mail, et tous ses personnages, en
// ligne ou non, sur tous ses comptes de jeu.
//
// CZ : [packetType:2][packetLength:2][account_id:4]. Fixe 8. Le compte de jeu
// désigné n'a pas besoin d'être connecté. Une demande hors cadence
// (MOONLIGHT_THROTTLE_ACCOUNT_CARD) est ignorée, sans réponse.
//
// 🔴 Gate SERVEUR : niveau de groupe >= 80 pour la fiche, le même que
// l'inspecteur. L'e-mail ne part qu'à MOONLIGHT_ACCOUNT_CARD_EMAIL_LEVEL et
// plus ; en dessous, le champ reste vide et EMAIL_WITHHELD est posé.
//
// 🔴 Un compte d'un groupe de niveau SUPÉRIEUR à celui du demandeur n'est pas
// décrit (DENIED), et ses personnages ne paraissent pas sur la fiche d'un
// compte voisin : la règle de @who.
//
// Le nom et l'e-mail viennent de `moonlight_account`, que le site recopie à
// chaque connexion au jeu ; CARD_ABSENT dit qu'il ne l'a pas encore fait pour
// ce membre. Un compte de jeu non rattaché (moonlight_id 0) ne liste que ses
// propres personnages.
//
// ZC : [packetType:2][packetLength:2][account_id:4][status:1][flags:1]
//      [moonlight_id:4][username:64][email:100][card_updated:4], puis une
//      entrée de 80 octets par personnage, au plus MOONLIGHT_ACCOUNT_CARD_CHARS_MAX,
//      rangés par compte de jeu puis par emplacement. Seul FOUND porte des entrées.
// ⚠ Valeurs sur le fil : on AJOUTE en fin, jamais au milieu.
enum e_moonlight_account_card_status : uint8 {
	MOONLIGHT_ACCOUNT_CARD_FOUND       = 0, ///< la fiche suit
	MOONLIGHT_ACCOUNT_CARD_DENIED      = 1, ///< le demandeur n'est pas staff, ou la cible le dépasse
	MOONLIGHT_ACCOUNT_CARD_MISSING     = 2, ///< aucun compte de jeu sous ce numéro
	MOONLIGHT_ACCOUNT_CARD_READ_FAILED = 3, ///< une requête a échoué (la console du serveur dit pourquoi)
};

enum e_moonlight_account_card_flag : uint8 {
	MOONLIGHT_ACCOUNT_CARD_EMAIL_WITHHELD = 0x01, ///< le demandeur n'a pas le niveau de l'e-mail
	MOONLIGHT_ACCOUNT_CARD_CARD_ABSENT    = 0x02, ///< le site n'a pas encore recopié nom et e-mail
	MOONLIGHT_ACCOUNT_CARD_TRUNCATED      = 0x04, ///< des personnages au-delà du plafond sont tus
};

enum e_moonlight_account_card_char_flag : uint8 {
	MOONLIGHT_ACCOUNT_CARD_CHAR_ONLINE = 0x01, ///< le personnage est en jeu
	MOONLIGHT_ACCOUNT_CARD_CHAR_BANNED = 0x02, ///< son compte de jeu est bloqué ou banni
};

/// Le niveau de groupe à partir duquel l'e-mail du membre part.
#define MOONLIGHT_ACCOUNT_CARD_EMAIL_LEVEL 99
/// Le plus de personnages qu'une fiche porte.
#define MOONLIGHT_ACCOUNT_CARD_CHARS_MAX 120
/// La place du nom du membre : le plafond de phpBB est plus bas.
#define MOONLIGHT_ACCOUNT_CARD_USERNAME_LENGTH 64
/// La place de l'e-mail : la colonne de phpBB.
#define MOONLIGHT_ACCOUNT_CARD_EMAIL_LENGTH 100

struct PACKET_MOONLIGHT_ACCOUNT_CARD_CHAR {
	uint32 account_id;
	uint32 char_id;
	char   login[NAME_LENGTH];   ///< l'identifiant du compte de jeu (login.userid)
	char   name[NAME_LENGTH];
	char   map[MAP_NAME_LENGTH]; ///< la dernière carte enregistrée
	uint16 job;
	uint16 base_level;
	uint16 job_level;
	uint32 last_login;           ///< secondes depuis 1970, UTC ; 0 : jamais entré
	uint8  flags;                ///< e_moonlight_account_card_char_flag
	uint8  group_level;          ///< le niveau du groupe de son compte de jeu
} __attribute__((packed));

struct PACKET_CZ_MOONLIGHT_REQ_ACCOUNT_CARD {
	int16  packetType;
	int16  packetLength;
	uint32 account_id;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_REQ_ACCOUNT_CARD, 0x0f8c);

struct PACKET_ZC_MOONLIGHT_ACCOUNT_CARD {
	int16  packetType;
	int16  packetLength;
	uint32 account_id;   ///< écho de la demande : le client apparie par lui
	uint8  status;       ///< e_moonlight_account_card_status
	uint8  flags;        ///< e_moonlight_account_card_flag
	uint32 moonlight_id; ///< le compte Moonlight (login.user_id) ; 0 : non rattaché
	char   username[MOONLIGHT_ACCOUNT_CARD_USERNAME_LENGTH]; ///< vide : inconnu
	char   email[MOONLIGHT_ACCOUNT_CARD_EMAIL_LENGTH];       ///< vide : inconnu ou retenu
	uint32 card_updated; ///< dernière recopie par le site, secondes depuis 1970, UTC ; 0 : jamais
	PACKET_MOONLIGHT_ACCOUNT_CARD_CHAR entries[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ACCOUNT_CARD, 0x0f8d);

// [Stingor] ZC_MOONLIGHT_QUEST_ITEMS (0x0F8E) — les items que des quêtes du
// journal demandent d'avoir dans le sac (nœud Items de quest_db). Le serveur ne
// les compte pas : le client lit son inventaire, le script vérifie et retire.
//
// Chaque bloc REMPLACE ce que le client tenait pour cette quête ; un bloc sans
// item l'efface. Part après la liste du journal, à la première annonce de la
// session, après chaque quête ajoutée et au rechargement de la base.
//
// 🔴 NE PART QU'AUX SESSIONS VÉRIFIÉES.
//
// Layout : [type:2][len:2][quest_count:2]
//          puis quest_count × { quest_id:4, item_count:1, item_count × { item_id:4, amount:2 } }
struct PACKET_ZC_MOONLIGHT_QUEST_ITEMS {
	int16  packetType;
	int16  packetLength;
	uint16 quest_count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_QUEST_ITEMS, 0x0f8e);

// ── [Stingor] Les documents du joueur, gardés par compte (0x0F8F à 0x0F92) ──
//
// Une copie de ce que le client garde pour le joueur, qu'il reprend après une
// réinstallation ou sur une autre machine. Voir account_save.cpp, l'ADR 0175 de
// moonclient et le cahier de son lot 26 (docs/survivors/lot-26-carnet-serveur.md).
//
// `document`, dans chaque trame : 0 le carnet du mode survivors, 1 les réglages du
// client. Un autre numéro est refusé (verdict 4, résultat 6).
//
// 🔴 Le client n'émet ni 0x0F8F ni 0x0F91 avant d'avoir lu
// MOONCLIENT_RULE_ACCOUNT_SAVE, et le serveur n'émet 0x0F90 et 0x0F92 qu'en
// réponse. Seule une session vérifiée et chargée est entendue.
// 🔴 Aucune trame du client ne porte de compte : c'est celui de la session.
//
// Tout est petit-boutiste ; `len` compte la trame entière. Un document fait de 1 à
// 256 Kio et voyage en morceaux de 1 à 1024 octets ; chaque morceau redit
// l'en-tête, et `offset` est la somme des octets déjà partis.

// CZ : demande un document. Fixe 9.
//   revision : celle que le client tient déjà, 0 pour recevoir les octets.
struct PACKET_CZ_MOONLIGHT_ACCOUNT_SAVE_GET {
	int16  packetType;
	int16  packetLength;
	uint8  document;
	uint32 revision;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_ACCOUNT_SAVE_GET, 0x0f8f);

// ZC : le document rangé. VARIABLE : 64, puis le morceau quand `result` vaut 0.
//   result  : 0 les octets suivent ; 1 la révision demandée est celle en place
//             (sans octets, sa somme jointe) ; 2 aucun document ; 3 compte de jeu
//             sans compte Moonlight ; 4 trop tôt ; 5 base en panne ; 6 document
//             inconnu, dont le numéro est rendu tel quel. De 2 à 6, les
//             champs après `user_id` sont à 0.
//   user_id : le compte Moonlight de la SESSION, qui nomme le fichier du client.
//   updated_at : secondes UTC de la dernière écriture.
struct PACKET_ZC_MOONLIGHT_ACCOUNT_SAVE_DATA {
	int16  packetType;
	int16  packetLength;
	uint8  document;
	uint8  result;
	uint32 user_id;
	uint32 revision;
	int64  updated_at;
	uint16 format;
	uint32 total;
	uint8  sha256[32];
	uint32 offset;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ACCOUNT_SAVE_DATA, 0x0f90);

// CZ : un morceau du document à ranger. VARIABLE : 83, puis le morceau.
//   base_revision, base_sha256 : la version dont le client est parti ; 0 et des
//     zéros quand le compte n'a pas ce document. Une autre version en place refuse
//     l'envoi : rien ne s'écrase.
struct PACKET_CZ_MOONLIGHT_ACCOUNT_SAVE_PUT {
	int16  packetType;
	int16  packetLength;
	uint8  document;
	uint32 base_revision;
	uint8  base_sha256[32];
	uint16 format;
	uint32 total;
	uint8  sha256[32];
	uint32 offset;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_ACCOUNT_SAVE_PUT, 0x0f91);

// ZC : le verdict d'un envoi, UN par envoi. Fixe 42.
//   verdict  : 0 rangé, 1 conflit, 2 trop tôt, 3 occupé, 4 refusé, 5 base en
//              panne, 6 compte de jeu sans compte Moonlight.
//   revision : la révision neuve quand il est rangé, 0 sinon.
//   sha256   : celle de l'envoi jugé.
struct PACKET_ZC_MOONLIGHT_ACCOUNT_SAVE_VERDICT {
	int16  packetType;
	int16  packetLength;
	uint8  document;
	uint8  verdict;
	uint32 revision;
	uint8  sha256[32];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ACCOUNT_SAVE_VERDICT, 0x0f92);

// ── [Stingor] Les tablettes de runes (CZ 0x0F93 -> ZC 0x0F94) ───────────────
//
// La fenêtre des runes de moonclient. Le client connaît les runes, les ensembles,
// leurs coûts et leurs bonus par une table livrée avec lui ; le serveur ne dit
// que la PROGRESSION du compte, et juge chaque geste. Voir rune_tablet.hpp.
//
// 🔴 Le client n'émet pas 0x0F93 avant d'avoir lu MOONCLIENT_RULE_RUNE_TABLET, et
// le serveur n'émet 0x0F94 qu'en réponse : UNE réponse par commande.

// CZ : une commande. Fixe 14, déclarée VARIABLE pour qu'un champ puisse s'ajouter.
//   cmd    : e_rune_tablet_cmd.
//   arg    : la rune, l'ensemble, ou la carte (id SERVEUR), selon la commande.
//   amount : la case de la récompense, ou le nombre de cartes ; sinon 0.
//   album  : 1 quand la carte vient de la réserve de l'album.
struct PACKET_CZ_MOONLIGHT_RUNE_CMD {
	int16  packetType;
	int16  packetLength;
	uint8  cmd;
	uint32 arg;
	uint32 amount;
	uint8  album;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_RUNE_CMD, 0x0f93);

// ZC : l'issue d'une commande, et l'état ENTIER du compte. VARIABLE : 23, puis
// dans cet ordre les runes actives, les ensembles activés, les cartes que le
// joueur peut décomposer, et ce que la décomposition a rendu.
//   result   : e_rune_result.
//   cmd, arg : ceux de la commande jugée.
//   complete : 0 quand la commande est arrivée trop tôt : seule l'issue compte,
//              les listes sont vides et l'état du client ne change pas.
//   active   : l'ensemble équipé par ce personnage, 0 sans.
struct MOONLIGHT_RUNE_STATE_RUNE {
	uint32 rune_id;
} __attribute__((packed));

struct MOONLIGHT_RUNE_STATE_SET {
	uint32 set_id;
	uint8  level;
	uint32 pity;    ///< chance accumulée par les échecs, sur 100 000
	uint32 rewards; ///< un bit par récompense prise
} __attribute__((packed));

struct MOONLIGHT_RUNE_STATE_CARD {
	uint32 nameid;
	uint32 bag;
	uint32 album;
} __attribute__((packed));

struct MOONLIGHT_RUNE_STATE_GAIN {
	uint32 nameid;
	uint32 amount;
} __attribute__((packed));

struct PACKET_ZC_MOONLIGHT_RUNE_STATE {
	int16  packetType;
	int16  packetLength;
	uint8  result;
	uint8  cmd;
	uint8  complete;
	uint32 arg;
	uint32 active;
	uint16 rune_count;
	uint16 set_count;
	uint16 card_count;
	uint16 gain_count;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_RUNE_STATE, 0x0f94);

// ── [Stingor] Le classement des mini-jeux (0x0F96 à 0x0F9F) ─────────────────
//
// Rojeweled et Roggle se jouent entièrement dans le client. Une partie CLASSÉE
// part d'un jeton et d'une graine que le serveur délivre (BEGIN -> TICKET), et
// finit par ses coups (END -> RESULT). Le serveur les range dans la table que le
// site partage (sql-files/moonlight_minigames.sql) ; le site les rejoue dans la
// minute et en trouve le score. Un score du client ne se lit jamais : aucun champ
// n'en porte. Voir minigame_ranking.cpp, et l'ADR 0178 de moonclient.
//
// 🔴 Le client n'émet rien avant d'avoir lu MOONCLIENT_RULE_MINIGAME_RANKING, et le
// serveur n'émet qu'en réponse.
//
// Tout est petit-boutiste ; `len` compte la trame entière, en-tête compris.
//   game  : 0 Rojeweled, 1 Roggle.
//   mode  : 0 partie libre, 1 défi du jour (Roggle), 2 rejouer le dessin de la
//           dernière partie libre (Roggle), sur une graine neuve.
//   board : 0 parties libres, 1 défi du jour (Roggle).

/// La version des règles que le site sait rejouer (MinigameScores::RULESET de
/// moonlight-web) : à monter avec elle quand une même partie finit à un autre score.
#define MOONLIGHT_MINIGAME_RULESET 2

// CZ : demande d'une partie. Fixe 9.
//   flags : MOONLIGHT_MINIGAME_SKIP_REVEALED, MOONLIGHT_MINIGAME_DRAWN_BOARD.
/// Écarte les objets du carnet d'une partie libre.
#define MOONLIGHT_MINIGAME_SKIP_REVEALED 0x01
/// Un plateau dessiné, sans objet : l'image du client n'est pas celle du serveur.
#define MOONLIGHT_MINIGAME_DRAWN_BOARD 0x02
struct PACKET_CZ_MOONLIGHT_MINIGAME_BEGIN {
	int16  packetType;
	int16  packetLength;
	uint16 ruleset;
	uint8  game;
	uint8  mode;
	uint8  flags;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_MINIGAME_BEGIN, 0x0f96);

// ZC : le jeton. Fixe 63. Une demande accordée abandonne la partie que le compte
// avait ouverte au même jeu, en jeu ou sur le site.
//   result       : 0 accordé, 1 version, jeu ou mode inconnu, 2 compte non
//                  rattaché, 3 trop tôt, 4 défi du jour pas encore tiré, 5 base en
//                  panne. Tout le reste est à 0 hors de 0, sauf game, mode et
//                  server_utc.
//   mode         : celui de la partie OUVERTE : 0 quand il n'y avait rien à rejouer.
//   item_id      : l'objet dont l'image trace le plateau, 0 pour un plateau dessiné.
//   day          : le jour UTC du défi depuis 1970, 0 pour une partie libre.
//   image_sha256 : somme du fichier BMP de l'image de collection ; des zéros quand
//                  le serveur ne la connaît pas. Une autre image trace un autre
//                  plateau : le client compare avant de jouer.
struct PACKET_ZC_MOONLIGHT_MINIGAME_TICKET {
	int16  packetType;
	int16  packetLength;
	uint8  result;
	uint8  game;
	uint8  mode;
	uint32 ticket;
	uint32 seed;
	uint32 item_id;
	uint32 day;
	int64  server_utc;
	uint8  image_sha256[32];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_MINIGAME_TICKET, 0x0f97);

// CZ : les coups d'une partie finie. VARIABLE : 9, puis les coups.
//   Rojeweled : 60 octets, deux cases (0 à 63) par échange.
//   Roggle    : 8 octets par tir, 200 au plus : le pas de physique où il part
//               (uint32) et le point visé en seizièmes de pixel (deux int16).
struct PACKET_CZ_MOONLIGHT_MINIGAME_END {
	int16  packetType;
	int16  packetLength;
	uint32 ticket;
	uint8  game;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_MINIGAME_END, 0x0f98);

// ZC : ce que le serveur a fait de la partie. Fixe 9.
//   verdict : 0 rangée (ou déjà rangée), le site la rejoue ; 1 jeton inconnu,
//             abandonné ou déjà jugé ; 2 refusée ; 3 à redire plus tard.
struct PACKET_ZC_MOONLIGHT_MINIGAME_RESULT {
	int16  packetType;
	int16  packetLength;
	uint32 ticket;
	uint8  verdict;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_MINIGAME_RESULT, 0x0f99);

// CZ : demande d'un tableau. Fixe 6.
struct PACKET_CZ_MOONLIGHT_MINIGAME_BOARD {
	int16 packetType;
	int16 packetLength;
	uint8 game;
	uint8 board;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_MINIGAME_BOARD, 0x0f9a);

// ZC : un tableau, du premier au dixième. VARIABLE : 16, puis 68 par ligne.
//   pending  : 1 quand une partie du compte attend le site.
//   own_rank : 0 quand le compte n'y est pas.
//   name     : le pseudo du forum, terminé par un zéro, dans l'encodage de la
//              connexion SQL du serveur, comme celui de la fiche de compte (0x0F8D).
struct PACKET_ZC_MOONLIGHT_MINIGAME_BOARD_entry {
	uint32 score;
	char   name[64];
} __attribute__((packed));
struct PACKET_ZC_MOONLIGHT_MINIGAME_BOARD {
	int16  packetType;
	int16  packetLength;
	uint8  game;
	uint8  board;
	uint8  pending;
	uint32 own_score;
	uint32 own_rank;
	uint8  count;
	PACKET_ZC_MOONLIGHT_MINIGAME_BOARD_entry entries[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_MINIGAME_BOARD, 0x0f9b);

// CZ : demande du carnet de Roggle. Fixe 4.
struct PACKET_CZ_MOONLIGHT_MINIGAME_NOTEBOOK {
	int16 packetType;
	int16 packetLength;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_MINIGAME_NOTEBOOK, 0x0f9c);

// ZC : le carnet. VARIABLE : 9, puis un uint32 par objet dévoilé, croissants.
//   total       : combien d'objets se jouent.
//   import_open : 1 tant que ce compte peut encore verser le carnet de son PC.
struct PACKET_ZC_MOONLIGHT_MINIGAME_NOTEBOOK {
	int16  packetType;
	int16  packetLength;
	uint32 total;
	uint8  import_open;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_MINIGAME_NOTEBOOK, 0x0f9d);

// CZ : LE CARNET DU PC, versé une seule fois par compte. VARIABLE : 5, puis un
// uint32 par objet, croissants, MOONLIGHT_MINIGAME_IMPORT_MOST au plus.
//   last : 1 sur le dernier morceau, qui ferme le versement pour ce compte.
//
// 🔴 RIEN NE PROUVE CES OBJETS : le client les tenait seul avant le carnet commun.
// Ils n'entrent qu'au carnet, jamais au classement, et n'y valent aucune récompense.
//
// ⚠ PAR MORCEAUX : le tampon de réception d'une session fait 2 Kio, et une trame
// plus grande la couperait.
#define MOONLIGHT_MINIGAME_IMPORT_MOST 400
struct PACKET_CZ_MOONLIGHT_MINIGAME_IMPORT {
	int16 packetType;
	int16 packetLength;
	uint8 last;
} __attribute__((packed));
DEFINE_PACKET_HEADER(CZ_MOONLIGHT_MINIGAME_IMPORT, 0x0f9e);

// ZC : ce que le serveur a fait d'un morceau. Fixe 9.
//   first   : le premier objet du morceau, pour le reconnaître ; 0 s'il est illisible.
//   verdict : 0 pris, au suivant ; 1 le versement est clos ; 2 refusé, ne pas le
//             redire ; 3 à redire plus tard.
struct PACKET_ZC_MOONLIGHT_MINIGAME_IMPORTED {
	int16  packetType;
	int16  packetLength;
	uint32 first;
	uint8  verdict;
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_MINIGAME_IMPORTED, 0x0f9f);

// ── [Stingor] LES DÉLAIS DE RÉUTILISATION DES ITEMS (ZC 0x0FA0) ─────────────
//
// Tous les items que ce joueur ne peut pas réutiliser encore (nœud Delay
// d'item_db). Un délai porté par un statut partagé bloque tous les items qui le
// nomment : chacun a son entrée.
//
// 🔴 LA LISTE EST ENTIÈRE : elle REMPLACE celle que le client tenait, et un
// paquet sans entrée les lève tous. Part après un usage qui pose un délai, à la
// première annonce de la session et au rechargement d'item_db. Une échéance ne
// se dit pas : le client la compte.
//
// 🔴 NE PART QU'À QUI ANNONCE MOONLIGHT_UI_ITEM_DELAYS.
//
// Layout : [type:2][len:2], puis { item_id:4, remaining_ms:4, total_ms:4 }
struct PACKET_ZC_MOONLIGHT_ITEM_DELAYS_entry {
	uint32 item_id;
	uint32 remaining_ms;
	uint32 total_ms;
} __attribute__((packed));
struct PACKET_ZC_MOONLIGHT_ITEM_DELAYS {
	int16 packetType;
	int16 packetLength;
	PACKET_ZC_MOONLIGHT_ITEM_DELAYS_entry entries[];
} __attribute__((packed));
DEFINE_PACKET_HEADER(ZC_MOONLIGHT_ITEM_DELAYS, 0x0fa0);

// NOTE: there is no ZC_MOONLIGHT_MAP packet. The client reads the
// current map name from the standard 0x0091 ZC_NPCACK_MAPMOVE packet instead.
// Historique : les anciens opcodes 0x0BFx/0x0C2x partageaient des entrées du
// client Ragexe (longueurs fixes) et pouvaient désync le flux. Tous migrés dans
// la zone sûre 0x0F00+ (2026-07-03). Le prochain opcode libre se lit
// dans ce fichier (0x0FA1 au 2027-01-01).

#if !defined(sun) && (!defined(__NETBSD__) || __NetBSD_Version__ >= 600000000) // NetBSD 5 and Solaris don't like pragma pack but accept the packed attribute
#pragma pack(pop)
#endif // not NetBSD < 6 / Solaris

#endif /* MAP_PACKETS_STRUCT_HPP */

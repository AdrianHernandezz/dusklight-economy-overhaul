// Economy Overhaul
//
// 1. Prices: scales what vendors charge by a configurable percentage (default 200% = x2).
//    - Dialogue shops (Malo Mart, Barnes, Coro, Chudley, Fyer, etc.): every TP shop purchase runs
//      through the message flow. The "rupee check" branch (query004) decides if you can afford it
//      and the "remove rupees" event (event003) takes the money. Both are scaled by the same rule.
//    - Honor-system / total-price shops (Trill's stand, Sera's milk): their running total goes
//      through dMsgObject_addTotalPrice, which is scaled at the source.
//    Selling (rupees going *to* you) is never touched.
//
// 2. "Blue Potion Delay" toggle (off by default):
//    - The Goron kid vendor in Kakariko (F_SP109) no longer sells the Blue Potion.
//    - Once Malo Mart has taken over the Castle Town shop (R_SP160, event flag F_0281), the Blue
//      Potion's spot shows the small sold-out crate sign with a custom message until City in the
//      Sky is cleared (event flag F_0268). Chudley's shop (before F_0281) is left vanilla.
//    - After City in the Sky is cleared, the postman delivers a letter from Malo Mart announcing it.
//    Shop changes apply the next time the shop's area loads.
//
// 3. "Pack choices for arrows" toggle (on by default): buying arrows offers the usual amount, about
//    half the quiver or all of it. Bombs are sold as in vanilla.
//
// 4. "Show multiplied prices in dialogue" toggle (on by default): English and Japanese messages that name a
//    price show the multiplied amount, rewritten each time the message is shown.
//
// 5. Capacities in text: the wallet, quiver and slingshot unlock messages and descriptions name
//    the capacities the game reports, so they follow Dusklight's Bigger Wallets option and mods
//    such as Custom Capacities. Automatic, no setting.
//
// 6. Golden bugs (two toggles, on by default): a bug brought back by the clawshot or boomerang
//    is caught as it reaches Link, and bugs already in the collection no longer appear in the field.
//
// 7. Agitha's rewards: a choice of which Rupees she gives for a single bug and for completing a
//    pair, from yellow / red to silver / gold (vanilla purple / orange). The Gold Rupee (500) is
//    new: reserved item slot 0x13, tinted gold.

#include "mods/service.hpp"
#include "mods/svc/config.h"
#include "mods/svc/flow.h"
#include "mods/svc/hook.hpp"
#include "mods/items.h"
#include "mods/svc/item.h"
#include "mods/svc/log.h"
#include "mods/svc/message.h"
#include "mods/svc/ui.h"

#include "d/actor/d_a_alink.h"
#include "d/actor/d_a_demo_item.h"
#include "d/actor/d_a_itembase.h"
#include "d/actor/d_a_obj_mato.h"
#include "d/actor/d_a_player.h"
#include "d/actor/d_a_shop_item.h"
#include "d/actor/d_a_tag_shop_item.h"
#include "d/d_com_inf_game.h"
#include "d/d_insect.h"
#include "d/d_item.h"
#include "d/d_item_data.h"
#include "d/d_menu_insect.h"
#include "d/d_menu_ring.h"
#include "d/d_meter2_info.h"
#include "d/d_msg_flow.h"
#include "d/d_msg_class.h"
#include "d/d_msg_object.h"
#include "d/d_msg_string_base.h"
#include "d/d_shop_system.h"
#include <dolphin/dvd.h>
#include "SSystem/SComponent/c_math.h"
#include "f_op/f_op_actor_mng.h"
#include "f_pc/f_pc_manager.h"
#include "f_pc/f_pc_method.h"
#include "f_pc/f_pc_name.h"

#include <algorithm>
#include <initializer_list>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

DEFINE_MOD();

IMPORT_SERVICE(LogService, svc_log);
IMPORT_SERVICE(HookService, svc_hook);
IMPORT_SERVICE(ConfigService, svc_config);
IMPORT_SERVICE(UiService, svc_ui);
IMPORT_SERVICE(FlowService, svc_flow);
IMPORT_SERVICE(MessageService, svc_message);
IMPORT_SERVICE(ItemService, svc_item);

DEFINE_HOOK(&dMsgFlow_c::query004, FlowRupeeCheck);
DEFINE_HOOK(&dMsgFlow_c::event003, FlowRemoveRupees);
DEFINE_HOOK(dMsgObject_addTotalPrice, AddTotalPrice);
DEFINE_HOOK(&daTag_ShopItem_c::create, ShopItemTagCreate);
DEFINE_HOOK(&daTag_ShopItem_c::Execute, ShopItemTagExecute);
DEFINE_HOOK(&daShopItem_c::getShopArcname, ShopItemArcname);
DEFINE_HOOK(&dShopSystem_c::searchItemActor, ShopSearchItems);
DEFINE_HOOK(&dMsgStringBase_c::getStringLocal, MsgStringGet);
DEFINE_HOOK(&dMsgStringBase_c::getStringPageLocal, MsgStringGetPage);
DEFINE_HOOK(&dMsgObject_c::getLetterName, MsgLetterName);
DEFINE_HOOK(&dInsect_c::Insect_GetDemoMain, InsectGetDemo);
DEFINE_HOOK(static_cast<void (daPy_boomerangMove_c::*)(const cXyz*)>(
                &daPy_boomerangMove_c::initOffset),
    BoomerangCatch);
DEFINE_HOOK(&daPy_boomerangMove_c::posMove, BoomerangCarry);
DEFINE_HOOK(&execItemGet, GoldRupeeGet);
DEFINE_HOOK(&J3DAnmTevRegKey::getTevColorReg, TevColorReg);
DEFINE_HOOK(&J3DAnmTevRegKey::getTevKonstReg, TevKonstReg);
DEFINE_HOOK(&dMeter2Info_c::getItemType, MeterItemType);
DEFINE_HOOK(&dMeter2Info_c::set1stColor, MeterIconColor);
DEFINE_HOOK(&daAlink_c::setGetItemFace, GetItemFace);
DEFINE_HOOK(&daAlink_c::setGetSubBgm, GetItemJingle);
DEFINE_HOOK(&daDitem_c::action, DemoItemAction);
DEFINE_HOOK(&jmessage_tRenderingProcessor::do_color, MessageColor);
DEFINE_HOOK(&daAlink_c::setDamagePoint, LinkDamage);
DEFINE_HOOK(&daAlink_c::execute, LinkExecute);
DEFINE_HOOK(&daAlink_c::checkMagicArmorHeavy, ArmorHeavy);
DEFINE_HOOK(&daAlink_c::checkMagicArmorNoDamage, ArmorNoDamage);
DEFINE_HOOK(&dComIfGp_setItemRupeeCount, RupeeCount);
DEFINE_HOOK(&fopAcM_getItemNoFromTableNo, DropTableItem);
DEFINE_HOOK(&dMsgFlow_c::event002, FlowAddRupees);
DEFINE_HOOK(&dMsgFlow_c::event008, FlowEventStart);
DEFINE_HOOK(&daObjMATO_c::getRupee, PlummRupee);
DEFINE_HOOK(&fpcMtd_Execute, ProcessExecute);
DEFINE_HOOK(&dComIfGs_getRupee, GetRupee);
DEFINE_HOOK(&dSv_player_status_a_c::getRupeeMax, RupeeMax);
DEFINE_HOOK(&fopAcM_createItem, CreateItem);
DEFINE_HOOK(&daItemBase_c::getTevFrm, ItemTevFrame);

namespace {

// ---------------------------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------------------------

constexpr int64_t kDefaultPercent = 200;
constexpr int64_t kMinPercent = 100;
constexpr int64_t kMaxPercent = 500;

constexpr const char* kRevampLabel = "Blue Potion Delay";
constexpr const char* kRevampDescription =
    "Enable if you want the blue potion to be less accessible throughout your playthrough. "
    "Intended for playthroughs with little to no heart drops.";

ConfigVarHandle g_cvarPercent = 0;
ConfigVarHandle g_cvarRevamp = 0;
ConfigVarHandle g_cvarArmorDelay = 0;
ConfigVarHandle g_cvarScaleFunds = 0;    // Malo Mart fundraising goals follow the multiplier
ConfigVarHandle g_cvarScaleHena = 0;     // Hena's fishing-hole fees follow the multiplier
ConfigVarHandle g_cvarMinigamePay = 0;   // minigame Rupee payouts, percent

// Rupee changes made by these are never treated as fees or minigame payouts.
int g_itemGetDepth = 0;   // inside execItemGet (Rupees picked up or received)
int g_flowRupeeDepth = 0; // inside a message flow's Rupee event (shops, rewards)
bool g_plummPayout = false;  // inside Plumm's fruit-target payout
ConfigVarHandle g_cvarFillUp = 0;
ConfigVarHandle g_cvarInflation = 0;

bool inflation_enabled() {
    bool value = false;
    return g_cvarInflation != 0 &&
           svc_config->get_bool(mod_ctx, g_cvarInflation, &value) == MOD_OK && value;
}

// Real-world inflation from 2006 (the game's release) to 2026, by the loaded disc's region:
// US CPI 167%, euro area 154%, Japan 119%, South Korea 158%.
// The region is the 4th letter of the disc's game id (GZ2E, GZ2P, GZ2J; RZDE, RZDP, RZDJ on Wii).
int64_t inflation_percent() {
    const DVDDiskID* disc = DVDGetCurrentDiskID();
    switch (disc != nullptr ? disc->gameName[3] : 'E') {
    case 'P': return 154;
    case 'J': return 119;
    case 'K': return 158;
    default: return 167;
    }
}

int64_t multiplier_percent() {
    if (inflation_enabled()) {
        return inflation_percent();
    }
    int64_t value = kDefaultPercent;
    if (g_cvarPercent == 0 || svc_config->get_int(mod_ctx, g_cvarPercent, &value) != MOD_OK) {
        return kDefaultPercent;
    }
    return std::clamp(value, kMinPercent, kMaxPercent);
}

bool fill_up_enabled() {
    bool value = true;
    return g_cvarFillUp == 0 || svc_config->get_bool(mod_ctx, g_cvarFillUp, &value) != MOD_OK ||
           value;
}

bool revamp_enabled() {
    bool value = false;
    return g_cvarRevamp != 0 && svc_config->get_bool(mod_ctx, g_cvarRevamp, &value) == MOD_OK &&
           value;
}

bool armor_delay_enabled() {
    bool value = false;
    return g_cvarArmorDelay != 0 &&
           svc_config->get_bool(mod_ctx, g_cvarArmorDelay, &value) == MOD_OK && value;
}

// ---------------------------------------------------------------------------------------------
// Prices
// ---------------------------------------------------------------------------------------------

// Rounds to the nearest rupee, halves up (10.45 is 10, 10.50 is 11); negative amounts mirror
// positive ones, so +x and -x scale symmetrically (Trill adds and removes items).
int64_t scale(int64_t price) {
    const int64_t scaled = price * multiplier_percent();
    return scaled >= 0 ? (scaled + 50) / 100 : -((-scaled + 50) / 100);
}

uint32_t read_be_u32(const u8* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

int g_henaDepth = 0;  // > 0 while Hena's actor runs (see on_get_rupee_post)

// u16 dMsgFlow_c::query004(mesg_flow_node_branch*, fopAc_ac_c*, int)
// Original: returns 1 ("can't afford") when rupees < param; param 0 is a wallet-full check.
void on_rupee_check_post(ModContext*, void* args, void* retval, void*) {
    auto* node = mods::arg<mesg_flow_node_branch*>(args, 1);
    if (node == nullptr || retval == nullptr) {
        return;
    }
    const u16 price = node->param;
    if (price == 0) {
        return;
    }
    const int henaDepth = g_henaDepth;  // read the real wallet, not Hena's mapped one
    g_henaDepth = 0;
    *static_cast<u16*>(retval) = dComIfGs_getRupee() < scale(price) ? 1 : 0;
    g_henaDepth = henaDepth;
}

// int dMsgFlow_c::event003(mesg_flow_node_event*, fopAc_ac_c*)
// Original: dComIfGp_setItemRupeeCount(-price). We charge the difference on top.
HookAction on_flow_rupees_pre(ModContext*, void*, void*, void*) {
    ++g_flowRupeeDepth;
    return HOOK_CONTINUE;
}

void on_flow_rupees_done(ModContext*, void*, void*, void*) {
    g_flowRupeeDepth = std::max(0, g_flowRupeeDepth - 1);
}

void on_remove_rupees_post(ModContext* ctx, void* args, void* retval, void* user) {
    auto* node = mods::arg<mesg_flow_node_event*>(args, 1);
    if (node == nullptr) {
        on_flow_rupees_done(ctx, args, retval, user);
        return;
    }
    const int64_t price = static_cast<int32_t>(read_be_u32(node->params));
    if (price <= 0) {
        return;
    }
    const int64_t extra = scale(price) - price;
    if (extra > 0) {
        dComIfGp_setItemRupeeCount(static_cast<s32>(-extra));
    }
    on_flow_rupees_done(ctx, args, retval, user);
}

// void dMsgObject_addTotalPrice(s16 price): running total for Trill's stand and Sera's milk.
HookAction on_add_total_price_pre(ModContext*, void* args, void*, void*) {
    s16& price = mods::arg_ref<s16>(args, 0);
    price = static_cast<s16>(std::clamp<int64_t>(scale(price), INT16_MIN, INT16_MAX));
    return HOOK_CONTINUE;
}

// ---------------------------------------------------------------------------------------------
// Custom messages and flows
// ---------------------------------------------------------------------------------------------

constexpr uint16_t kGroupCount = 9;  // FlowService groups 0..8
constexpr uint16_t kEndNode = 0xFFFF;
constexpr uint8_t kAllLanguages[] = {
    MESSAGE_LANGUAGE_ENGLISH,
    MESSAGE_LANGUAGE_GERMAN,
    MESSAGE_LANGUAGE_FRENCH,
    MESSAGE_LANGUAGE_SPANISH,
    MESSAGE_LANGUAGE_ITALIAN,
    MESSAGE_LANGUAGE_JAPANESE,
};

void write_be_u16(uint8_t* p, uint16_t value) {
    p[0] = static_cast<uint8_t>(value >> 8);
    p[1] = static_cast<uint8_t>(value);
}

MessageEntryData message_entry(MessageDrawType drawType) {
    MessageEntryData entry{};
    entry.bytes[9] = MESSAGE_BOX_TALK;
    entry.bytes[10] = static_cast<uint8_t>(drawType);
    entry.bytes[11] = MESSAGE_POSITION_BOTTOM;
    entry.bytes[12] = 0xFF;
    entry.bytes[13] = 1;  // left-aligned lines
    write_be_u16(entry.bytes + 18, 0x0400);
    return entry;
}

void append_text(std::vector<uint8_t>& out, const char* text) {
    out.insert(out.end(), text, text + std::strlen(text));
}

// Control tags: 0x1A, total length, group, 16-bit type, then the tag's data.
void append_tag(std::vector<uint8_t>& out, uint8_t group, uint16_t type,
    std::initializer_list<uint8_t> data = {}) {
    out.push_back(0x1A);
    out.push_back(static_cast<uint8_t>(5 + data.size()));
    out.push_back(group);
    out.push_back(static_cast<uint8_t>(type >> 8));
    out.push_back(static_cast<uint8_t>(type));
    out.insert(out.end(), data.begin(), data.end());
}

void append_color(std::vector<uint8_t>& out, MessageTextColor color) {
    append_tag(out, 0xFF, 0, {static_cast<uint8_t>(color)});
}

struct RegisteredText {
    MessageId id = 0;
    MessageHandle handle = 0;
};

// Registers one message in a group, using the same English text for every game language.
ModResult register_text(uint16_t group, const std::vector<uint8_t>& text,
    const MessageEntryData& entry, RegisteredText& out) {
    std::vector<uint8_t> terminated = text;
    terminated.push_back(0);
    MessageVariantData variants[sizeof(kAllLanguages)];
    for (size_t i = 0; i < sizeof(kAllLanguages); ++i) {
        variants[i].language = kAllLanguages[i];
        variants[i].entry = entry;
        variants[i].text = terminated.data();
        variants[i].text_size = terminated.size();
    }
    return svc_message->register_message(
        mod_ctx, group, variants, sizeof(kAllLanguages), &out.id, &out.handle);
}

FlowNodeData message_node(uint16_t messageId, uint16_t next) {
    FlowNodeData node{};
    node.bytes[0] = 1;  // message node
    write_be_u16(node.bytes + 2, messageId);
    write_be_u16(node.bytes + 4, next);
    return node;
}

// ---------------------------------------------------------------------------------------------
// Reading the game's own message data (BMG)
// ---------------------------------------------------------------------------------------------

uint16_t read_be_u16(const u8* p) {
    return static_cast<uint16_t>((uint16_t(p[0]) << 8) | uint16_t(p[1]));
}

const u8* find_bmg_block(const void* bmg, const char* tag) {
    if (bmg == nullptr) {
        return nullptr;
    }
    const auto* data = static_cast<const u8*>(bmg);
    if (std::memcmp(data, "MESGbmg1", 8) != 0) {
        return nullptr;
    }
    const uint32_t blockCount = read_be_u32(data + 0x0C);
    const u8* block = data + 0x20;
    for (uint32_t i = 0; i < blockCount; ++i) {
        if (std::memcmp(block, tag, 4) == 0) {
            return block;
        }
        const uint32_t size = read_be_u32(block + 4);
        if (size < 8) {
            return nullptr;
        }
        block += size;
    }
    return nullptr;
}

// Finds the box settings (INF1 entry) of the first message shown by a vanilla flow, so the sign
// text uses the exact same box, text color and alignment as the shop's own item descriptions.
bool native_flow_entry(uint16_t flowId, MessageEntryData& out) {
    const void* bmg =
        flowId >= 3000 ? dMeter2Info_getMsgResource() : dMeter2Info_getStageMsgResource();
    const u8* labels = find_bmg_block(bmg, "FLI1");
    const u8* flow = find_bmg_block(bmg, "FLW1");
    const u8* info = find_bmg_block(bmg, "INF1");
    if (labels == nullptr || flow == nullptr || info == nullptr) {
        return false;
    }

    uint16_t start = kEndNode;
    const uint16_t labelCount = read_be_u16(labels + 8);
    for (uint16_t i = 0; i < labelCount; ++i) {
        const u8* label = labels + 0x10 + size_t(i) * 8;
        if ((read_be_u32(label) >> 16) == flowId) {
            start = read_be_u16(label + 4);
            break;
        }
    }

    // Walk the flow (events and branches lead through the edge table) to its first message.
    const uint16_t nodeCount = read_be_u16(flow + 8);
    const uint16_t edgeCount = read_be_u16(flow + 0x0A);
    const u8* nodes = flow + 0x10;
    const u8* edges = nodes + size_t(nodeCount) * 8;
    const auto edge = [&](uint16_t index) {
        return index < edgeCount ? read_be_u16(edges + size_t(index) * 2) : kEndNode;
    };
    std::vector<uint16_t> queue{start};
    for (size_t head = 0; head < queue.size() && head < 64; ++head) {
        const uint16_t index = queue[head];
        if (index >= nodeCount) {
            continue;
        }
        const u8* data = nodes + size_t(index) * 8;
        if (data[0] == NODETYPE_EVENT_e) {
            if (data[1] != FLOW_EVENT_JUMP_FLOW) {
                queue.push_back(edge(read_be_u16(data + 2)));
            }
            continue;
        }
        if (data[0] == NODETYPE_BRANCH_e) {
            for (uint8_t i = 0; i < data[1]; ++i) {
                queue.push_back(edge(static_cast<uint16_t>(read_be_u16(data + 6) + i)));
            }
            continue;
        }
        if (data[0] != NODETYPE_MESSAGE_e) {
            continue;
        }
        const uint16_t message = read_be_u16(data + 2);
        const uint16_t entryCount = read_be_u16(info + 8);
        const uint16_t entrySize = read_be_u16(info + 0x0A);
        if (message >= entryCount || entrySize < sizeof(out.bytes)) {
            return false;
        }
        std::memcpy(out.bytes, info + 0x10 + size_t(message) * entrySize, sizeof(out.bytes));
        std::memset(out.bytes, 0, 8);  // text offset, message id and event flag are not copied
        return true;
    }
    return false;
}

// Shop flows: the shop runs flow N when an item is selected and N+1 while hovering it, so each
// group gets two consecutive custom nodes that both show the sold-out text. They are built the
// first time the sign is shown, once the shop's own message data is loaded.
struct SignFlow {
    RegisteredText message;
    RegisteredText apology;
    FlowGraphHandle graph = 0;
    uint16_t firstNode = 0;
    bool ready = false;
    bool attempted = false;
};
enum SignKind : uint8_t { SIGN_BLUE_POTION, SIGN_MAGIC_ARMOR, SIGN_KIND_COUNT };
SignFlow g_signFlows[SIGN_KIND_COUNT][kGroupCount];
int32_t g_armorSoldFlow = -1;  // purchase flow of the Magic Armor's sold-out slot, once seen
int g_signWaitFrames = 0;

ModResult build_sign_flow(uint16_t group, SignKind kind, const MessageEntryData& entry,
    const MessageEntryData& apologyEntry, SignFlow& flow) {
    std::vector<uint8_t> text;
    std::vector<uint8_t> apology;
    if (kind == SIGN_MAGIC_ARMOR) {
        append_color(text, MESSAGE_COLOR_RED);
        append_text(text, "Magic Armor\n");
        append_color(text, MESSAGE_COLOR_WHITE);
        append_text(text,
            "This legendary armor is being restored\n"
            "by our finest craftsmen.\n");
        append_color(text, MESSAGE_COLOR_RED);
        append_text(text, "Coming soon!");
        append_color(text, MESSAGE_COLOR_DEFAULT);
        // Pressing A on the empty stand: the shopkeeper apologizes.
        append_text(apology,
            "We are terribly sorry, our craftsmen\n"
            "are still restoring the Magic Armor.\n");
        append_color(apology, MESSAGE_COLOR_RED);
        append_text(apology, "We'll update you soon!");
        append_color(apology, MESSAGE_COLOR_DEFAULT);
    } else {
        append_color(text, MESSAGE_COLOR_BLUE);
        append_text(text, "Blue Potion\n");
        append_color(text, MESSAGE_COLOR_WHITE);
        append_text(text,
            "The previous owner used to sell an expired\n"
            "and ineffective formulation.\n");
        append_color(text, MESSAGE_COLOR_RED);
        append_text(text, "New formulation soon!");
        append_color(text, MESSAGE_COLOR_DEFAULT);
        // Pressing A on the sign: the shopkeeper apologizes (box and bow copied from the Magic
        // Armor's sold-out answer).
        append_text(apology,
            "We are terribly sorry, our alchemists\n"
            "are working hard to offer you a new formulation.\n");
        append_color(apology, MESSAGE_COLOR_RED);
        append_text(apology, "We'll update you soon!");
        append_color(apology, MESSAGE_COLOR_DEFAULT);
    }
    ModResult result = register_text(group, text, entry, flow.message);
    if (result != MOD_OK) {
        return result;
    }
    result = register_text(group, apology, apologyEntry, flow.apology);
    if (result != MOD_OK) {
        return result;
    }

    result = svc_flow->begin_graph(mod_ctx, group, &flow.graph);
    if (result != MOD_OK) {
        return result;
    }
    uint16_t first = 0;
    uint16_t second = 0;
    result = svc_flow->allocate_node(mod_ctx, flow.graph, &first);
    if (result == MOD_OK) {
        result = svc_flow->allocate_node(mod_ctx, flow.graph, &second);
    }
    if (result == MOD_OK && second != first + 1) {
        result = MOD_CONFLICT;  // another mod freed nodes in between; skip this group
    }
    const FlowNodeData selectNode = message_node(flow.apology.id, kEndNode);
    const FlowNodeData hoverNode = message_node(flow.message.id, kEndNode);
    if (result == MOD_OK) {
        result = svc_flow->fill_node(mod_ctx, flow.graph, first, &selectNode);
    }
    if (result == MOD_OK) {
        result = svc_flow->fill_node(mod_ctx, flow.graph, second, &hoverNode);
    }
    if (result == MOD_OK) {
        result = svc_flow->commit_graph(mod_ctx, flow.graph);
    }
    if (result != MOD_OK) {
        svc_flow->remove_graph(mod_ctx, flow.graph);
        flow.graph = 0;
        return result;
    }
    flow.firstNode = first;
    flow.ready = true;
    {
        char message[128];
        std::snprintf(message, sizeof(message), "%s sign text ready: group %d, flows %d/%d",
            kind == SIGN_MAGIC_ARMOR ? "Magic Armor" : "Blue Potion", int(group), int(first),
            int(second));
        svc_log->info(mod_ctx, message);
    }
    return MOD_OK;
}

const SignFlow* sign_flow_for(s16 group, SignKind kind, uint16_t nativeFlowId) {
    if (group < 0 || group >= kGroupCount || kind >= SIGN_KIND_COUNT) {
        return nullptr;
    }
    SignFlow& flow = g_signFlows[kind][group];
    // Give the Magic Armor's sold-out slot a moment to load so its answer can be copied.
    if (!flow.attempted && g_armorSoldFlow < 0 && ++g_signWaitFrames < 60) {
        return nullptr;
    }
    if (!flow.attempted) {
        flow.attempted = true;
        MessageEntryData entry = message_entry(MESSAGE_DRAW_INSTANT);
        if (!native_flow_entry(static_cast<uint16_t>(nativeFlowId + 1), entry)) {
            svc_log->warn(mod_ctx, "could not read the shop's text style; using a default box");
        }
        MessageEntryData apologyEntry = message_entry(MESSAGE_DRAW_TYPED);
        if (!(g_armorSoldFlow >= 0 &&
                native_flow_entry(static_cast<uint16_t>(g_armorSoldFlow), apologyEntry)) &&
            !native_flow_entry(nativeFlowId, apologyEntry))
        {
            svc_log->warn(mod_ctx, "could not read the shopkeeper's answer style; using a default");
        }
        if (build_sign_flow(static_cast<uint16_t>(group), kind, entry, apologyEntry, flow) !=
            MOD_OK) {
            char message[96];
            std::snprintf(message, sizeof(message), "could not add the %s sold-out message for group %d",
                kind == SIGN_MAGIC_ARMOR ? "Magic Armor" : "Blue Potion", int(group));
            svc_log->warn(mod_ctx, message);
        }
    }
    return flow.ready ? &flow : nullptr;
}

// ---------------------------------------------------------------------------------------------
// Arrows: choose a pack (bombs stay vanilla; the bomb code paths are kept but not used)
// ---------------------------------------------------------------------------------------------
//
// Selecting arrows or bombs in a shop runs our own purchase talk instead of the vanilla one (the
// first node of the item's vanilla purchase flow is patched to lead into it), like Barnes sells
// his bombs:
//   "<10 arrows: 45 Rupees / 20 arrows: 90 Rupees / 30 arrows: 135 Rupees>"
//   "How many would you like?"  > 10 arrows / 20 arrows / 30 arrows   (B: nothing)
// The packs are the usual amount, about half the quiver or bomb bag and all of it, and each costs
// the vanilla price per arrow or bomb. Hovering the item still shows the vanilla description.

enum AmmoKind : uint8_t { AMMO_ARROWS, AMMO_BOMBS, AMMO_WATER_BOMBS, AMMO_BOMBLINGS };

struct AmmoItem {
    AmmoKind kind;
    uint8_t quantity;
};

bool ammo_item(uint8_t itemNo, AmmoItem& out) {
    switch (itemNo) {
    case dItemNo_ARROW_10_e: out = {AMMO_ARROWS, 10}; return true;
    case dItemNo_ARROW_20_e: out = {AMMO_ARROWS, 20}; return true;
    case dItemNo_ARROW_30_e: out = {AMMO_ARROWS, 30}; return true;
    case dItemNo_BOMB_5_e: out = {AMMO_BOMBS, 5}; return true;
    case dItemNo_BOMB_10_e: out = {AMMO_BOMBS, 10}; return true;
    case dItemNo_BOMB_20_e: out = {AMMO_BOMBS, 20}; return true;
    case dItemNo_BOMB_30_e: out = {AMMO_BOMBS, 30}; return true;
    case dItemNo_WATER_BOMB_5_e: out = {AMMO_WATER_BOMBS, 5}; return true;
    case dItemNo_WATER_BOMB_10_e: out = {AMMO_WATER_BOMBS, 10}; return true;
    case dItemNo_WATER_BOMB_20_e: out = {AMMO_WATER_BOMBS, 20}; return true;
    case dItemNo_WATER_BOMB_30_e: out = {AMMO_WATER_BOMBS, 30}; return true;
    case dItemNo_BOMB_INSECT_5_e: out = {AMMO_BOMBLINGS, 5}; return true;
    case dItemNo_BOMB_INSECT_10_e: out = {AMMO_BOMBLINGS, 10}; return true;
    case dItemNo_BOMB_INSECT_20_e: out = {AMMO_BOMBLINGS, 20}; return true;
    case dItemNo_BOMB_INSECT_30_e: out = {AMMO_BOMBLINGS, 30}; return true;
    // Some shelves (Malo Mart, the City in the Sky shop) show a plain bomb; the amount sold is
    // then read from the purchase talk.
    case dItemNo_NORMAL_BOMB_e: out = {AMMO_BOMBS, 0}; return true;
    case dItemNo_WATER_BOMB_e: out = {AMMO_WATER_BOMBS, 0}; return true;
    case dItemNo_POKE_BOMB_e: out = {AMMO_BOMBLINGS, 0}; return true;
    default: return false;
    }
}

u8 bomb_item_for(AmmoKind kind) {
    switch (kind) {
    case AMMO_WATER_BOMBS: return dItemNo_WATER_BOMB_e;
    case AMMO_BOMBLINGS: return dItemNo_POKE_BOMB_e;
    default: return dItemNo_NORMAL_BOMB_e;
    }
}

const char* ammo_name(AmmoKind kind) {
    switch (kind) {
    case AMMO_ARROWS: return "Arrows";
    case AMMO_WATER_BOMBS: return "Water Bombs";
    case AMMO_BOMBLINGS: return "Bomblings";
    default: return "Bombs";
    }
}

const char* ammo_unit(AmmoKind kind) {
    switch (kind) {
    case AMMO_ARROWS: return "arrows";
    case AMMO_WATER_BOMBS: return "water bombs";
    case AMMO_BOMBLINGS: return "bomblings";
    default: return "bombs";
    }
}

// Reads what a shop item's vanilla purchase flow sells: the amount handed over and the rupees it
// costs. Some shops (Barnes) let you pick between several packs in the talk itself and hand over
// the bombs with a "fill bomb bag" event, so the item on the shelf doesn't say how many you get.
// Each path through the flow is followed until it has both an amount (an item, bomb or arrow
// event, or a "do N bombs fit" check) and a price (a "remove rupees" event, or failing that a
// "do you have N rupees" check). The pack whose amount matches the shelf item is picked, else
// the smallest one.
bool native_flow_price(uint16_t flowId, uint8_t shelfQuantity, uint32_t& outPrice,
                       uint8_t& outQuantity, uint16_t& outStart) {
    const void* bmg =
        flowId >= 3000 ? dMeter2Info_getMsgResource() : dMeter2Info_getStageMsgResource();
    const u8* labels = find_bmg_block(bmg, "FLI1");
    const u8* flow = find_bmg_block(bmg, "FLW1");
    if (labels == nullptr || flow == nullptr) {
        return false;
    }
    uint16_t start = kEndNode;
    const uint16_t labelCount = read_be_u16(labels + 8);
    for (uint16_t i = 0; i < labelCount; ++i) {
        const u8* label = labels + 0x10 + size_t(i) * 8;
        if ((read_be_u32(label) >> 16) == flowId) {
            start = read_be_u16(label + 4);
            break;
        }
    }
    const uint16_t nodeCount = read_be_u16(flow + 8);
    const uint16_t edgeCount = read_be_u16(flow + 0x0A);
    if (start >= nodeCount) {
        return false;
    }
    outStart = start;
    const u8* nodes = flow + 0x10;
    const u8* edges = nodes + size_t(nodeCount) * 8;
    const auto edge = [&](uint16_t index) {
        return index < edgeCount ? read_be_u16(edges + size_t(index) * 2) : kEndNode;
    };

    struct Path {
        uint16_t node;
        uint32_t paid;     // "remove rupees"
        uint32_t checked;  // "do you have N rupees"
        uint32_t amount;
        uint8_t depth;
    };
    struct Pack {
        uint32_t price;
        uint32_t amount;
    };
    std::vector<Pack> packs;
    std::vector<Path> stack{{start, 0, 0, 0, 0}};
    for (int steps = 0; !stack.empty() && steps < 4096; ++steps) {
        Path path = stack.back();
        stack.pop_back();
        if (path.node >= nodeCount || path.depth >= 48) {
            if (path.node >= nodeCount && path.checked != 0 && path.amount != 0) {
                packs.push_back({path.checked, path.amount});  // ended without taking rupees
            }
            continue;
        }
        const u8* node = nodes + size_t(path.node) * 8;
        const uint16_t p0 = read_be_u16(node + 4);
        const uint16_t p1 = read_be_u16(node + 6);
        ++path.depth;
        switch (node[0]) {
        case NODETYPE_MESSAGE_e:
            path.node = read_be_u16(node + 4);
            stack.push_back(path);
            continue;
        case NODETYPE_BRANCH_e: {
            const uint16_t query = read_be_u16(node + 2);
            if (query == FLOW_QUERY_RUPEES && path.checked == 0) {
                path.checked = p0;
            } else if ((query == FLOW_QUERY_BOMBS_FIT || query == FLOW_QUERY_WATER_BOMBS_FIT ||
                           query == FLOW_QUERY_BOMBLINGS_FIT) && path.amount == 0)
            {
                path.amount = p0;
            }
            for (uint8_t i = 0; i < node[1]; ++i) {
                Path next = path;
                next.node = edge(static_cast<uint16_t>(p1 + i));
                stack.push_back(next);
            }
            continue;
        }
        case NODETYPE_EVENT_e:
            break;
        default:
            continue;
        }

        AmmoItem given{};
        switch (node[1]) {
        case FLOW_EVENT_REMOVE_RUPEES:
            path.paid = read_be_u32(node + 4);
            break;
        case FLOW_EVENT_GIVE_ITEM:
            if (ammo_item(static_cast<uint8_t>(p0), given)) {
                path.amount = uint32_t(given.quantity) * std::max<uint16_t>(p1, 1);
            }
            break;
        case FLOW_EVENT_FILL_BOMBS:
            if (p1 != 0) {
                path.amount = p1;
            } else {
                // Fill the bag: operation 0/6 bombs, 1/7 water bombs, 2/8 bomblings.
                static const u8 kinds[3] = {dItemNo_NORMAL_BOMB_e, dItemNo_WATER_BOMB_e,
                    dItemNo_POKE_BOMB_e};
                const u8 op = node[5];
                if (op <= 2 || (op >= 6 && op <= 8)) {
                    path.amount = dComIfGs_getBombMax(kinds[op % 6 % 3]);
                }
            }
            break;
        case FLOW_EVENT_FILL_ARROWS:
            path.amount = p1 != 0 ? p1 : dComIfGs_getArrowMax();
            break;
        default:
            break;
        }
        if (path.paid != 0 && path.amount != 0) {
            packs.push_back({path.paid, path.amount});
            continue;  // this path is a complete purchase
        }
        path.node = edge(read_be_u16(node + 2));
        stack.push_back(path);
    }

    const Pack* best = nullptr;
    for (const Pack& pack : packs) {
        if (pack.price == 0 || pack.amount == 0 || pack.amount > 255) {
            continue;
        }
        if (best == nullptr || (pack.amount == shelfQuantity && best->amount != shelfQuantity) ||
            (pack.amount < best->amount && best->amount != shelfQuantity))
        {
            best = &pack;
        }
    }
    if (best != nullptr) {
        outPrice = best->price;
        outQuantity = static_cast<uint8_t>(best->amount);
        return true;
    }

    // No amount found: fall back to the first price in the flow and the shelf item's amount.
    std::vector<uint16_t> queue{start};
    std::vector<bool> seen(nodeCount, false);
    uint32_t checkedPrice = 0;
    for (size_t head = 0; head < queue.size() && head < 64; ++head) {
        const uint16_t index = queue[head];
        if (index >= nodeCount || seen[index]) {
            continue;
        }
        seen[index] = true;
        const u8* node = nodes + size_t(index) * 8;
        switch (node[0]) {
        case NODETYPE_MESSAGE_e:
            queue.push_back(read_be_u16(node + 4));
            break;
        case NODETYPE_BRANCH_e: {
            const uint16_t query = read_be_u16(node + 2);
            if (query == FLOW_QUERY_RUPEES && checkedPrice == 0) {
                checkedPrice = read_be_u16(node + 4);
            }
            for (uint8_t i = 0; i < node[1]; ++i) {
                queue.push_back(edge(static_cast<uint16_t>(read_be_u16(node + 6) + i)));
            }
            break;
        }
        case NODETYPE_EVENT_e:
            if (node[1] == FLOW_EVENT_REMOVE_RUPEES) {
                outPrice = read_be_u32(node + 4);
                outQuantity = shelfQuantity;
                return outPrice > 0 && outQuantity > 0;
            }
            if (node[1] != FLOW_EVENT_JUMP_FLOW) {
                queue.push_back(edge(read_be_u16(node + 2)));
            }
            break;
        default:
            break;
        }
    }
    outPrice = checkedPrice;
    outQuantity = shelfQuantity;
    return outPrice > 0 && outQuantity > 0;
}

// One purchase talk per shop item (message group + vanilla flow + item).
struct AmmoOffer {
    bool used = false;
    bool ready = false;
    s16 group = 0;
    uint16_t nativeFlow = 0;
    uint8_t itemNo = 0;
    AmmoItem item{};
    uint32_t price = 0;  // vanilla price of the usual amount, before the multiplier
    uint16_t startNode = 0;  // first node of the vanilla purchase flow, which we patch
    FlowGraphHandle graph = 0;
    int capacities[3] = {};  // the capacities the pack choices were made for
    MessageHandle options[3] = {};
};
constexpr size_t kMaxOffers = 24;
AmmoOffer g_offers[kMaxOffers];

constexpr uint8_t kVanillaQuivers[3] = {30, 60, 100};

int quiver_tier() {
    return dComIfGs_isItemFirstBit(dItemNo_ARROW_LV3_e) ? 2 :
           dComIfGs_isItemFirstBit(dItemNo_ARROW_LV2_e) ? 1 :
                                                          0;
}

// The game only knows the size of the quiver you have, so for another quiver the save is briefly
// made to look like it has that one (its first-get flags and vanilla size), asked, and restored.
int quiver_capacity(uint8_t tier) {
    if (tier == quiver_tier()) {
        const int capacity = dComIfGs_getArrowMax();
        return capacity > 0 ? capacity : kVanillaQuivers[tier];  // no bow yet
    }
    dSv_player_item_max_c& max = g_dComIfG_gameInfo.info.getPlayer().getItemMax();
    const u8 savedMax = max.getArrowNum();
    const bool savedBig = dComIfGs_isItemFirstBit(dItemNo_ARROW_LV2_e) != 0;
    const bool savedGiant = dComIfGs_isItemFirstBit(dItemNo_ARROW_LV3_e) != 0;
    const auto set_flag = [](u8 item, bool on) {
        on ? dComIfGs_onItemFirstBit(item) : dComIfGs_offItemFirstBit(item);
    };
    set_flag(dItemNo_ARROW_LV2_e, tier >= 1);
    set_flag(dItemNo_ARROW_LV3_e, tier >= 2);
    max.setArrowNum(kVanillaQuivers[tier]);
    const int capacity = dComIfGs_getArrowMax();
    max.setArrowNum(savedMax);
    set_flag(dItemNo_ARROW_LV2_e, savedBig);
    set_flag(dItemNo_ARROW_LV3_e, savedGiant);
    return capacity > 0 ? capacity : kVanillaQuivers[tier];
}

// The capacities a quiver or bomb bag can have, smallest first. The talk has one set of pack
// choices per capacity, and picks the one that matches what the player carries now. Quivers ask
// the game, so a mod that changes their size (such as Custom Capacities) changes the packs too.
constexpr int kMaxCapacities = 3;
struct Capacities {
    int count;
    int values[kMaxCapacities];
};
Capacities capacities_for(AmmoKind kind) {
    switch (kind) {
    case AMMO_ARROWS: return {3, {quiver_capacity(0), quiver_capacity(1), quiver_capacity(2)}};
    case AMMO_WATER_BOMBS: return {2, {15, 30}};
    case AMMO_BOMBLINGS: return {2, {10, 20}};
    default: return {2, {30, 60}};
    }
}

int current_capacity(AmmoKind kind) {
    return kind == AMMO_ARROWS ? int(dComIfGs_getArrowMax())
                               : int(dComIfGs_getBombMax(bomb_item_for(kind)));
}

// The capacity set used for what the player carries now (the closest one if it's unusual).
int capacity_index(AmmoKind kind) {
    if (kind == AMMO_ARROWS) {
        return quiver_tier();
    }
    const Capacities caps = capacities_for(kind);
    const int capacity = current_capacity(kind);
    int best = 0;
    for (int i = 1; i < caps.count; ++i) {
        if (std::abs(caps.values[i] - capacity) < std::abs(caps.values[best] - capacity)) {
            best = i;
        }
    }
    return best;
}

// Three packs (the game's choice box holds three): the shop's usual amount, about half the
// capacity in round numbers, and all of it. With a normal bag this is exactly what Barnes sells:
// 10/20/30 bombs, 5/10/15 water bombs and 1/5/10 bomblings.
constexpr int kPackCount = 3;
void packs_for(int capacity, int usual, int (&out)[kPackCount]) {
    const int step = capacity >= 30 ? 10 : capacity >= 15 ? 5 : 1;
    out[0] = std::min(usual, capacity);
    out[2] = capacity;
    out[1] = (capacity / 2 + step / 2) / step * step;
    if (out[1] <= out[0] || out[1] >= out[2]) {
        out[1] = (out[0] + out[2]) / 2;
    }
}

// The messages of the purchase talk, registered once per message group.
struct AmmoMessages {
    bool attempted = false;
    bool ready = false;
    RegisteredText details, question, thanks, poor, full;
    RegisteredText overflow, sure, yesNo;  // "buy it anyway?", like Barnes with his bombs
};
AmmoMessages g_ammoMessages[kGroupCount];

FlowEventId g_eventBegin = 0;
FlowEventId g_eventPay = 0;
FlowQueryId g_queryCheck = 0;
FlowQueryId g_queryCapacity = 0;
bool g_ammoFlowsAvailable = false;

// What the talk that is running now offers.
struct AmmoQuote {
    const AmmoOffer* offer = nullptr;
    int capacityIndex = 0;
    int amount[kPackCount] = {};
    int64_t price[kPackCount] = {};  // multiplied
    int bag[kPackCount] = {-1, -1, -1};  // bomb bag slot 0-2, -1 if the pack doesn't fit
    bool emptyBag[kPackCount] = {};      // the bag has no bombs yet and takes this kind
    bool fits[kPackCount] = {};
    // Where a pack that doesn't fit goes if bought anyway: how many still fit, and the bag.
    int overflowRoom[kPackCount] = {};
    int overflowBag[kPackCount] = {-1, -1, -1};
    bool overflowEmptyBag[kPackCount] = {};
    bool canOverflow[kPackCount] = {};
    int selected = -1;  // the pack last checked, for the "buy it anyway" purchase
};
AmmoQuote g_quote;

const AmmoMessages* ammo_messages_for(uint16_t group) {
    AmmoMessages& messages = g_ammoMessages[group];
    if (messages.attempted) {
        return messages.ready ? &messages : nullptr;
    }
    messages.attempted = true;
    const MessageEntryData talk = message_entry(MESSAGE_DRAW_TYPED);

    std::vector<uint8_t> details;
    append_tag(details, 0x00, 53);  // the text filled in by the "begin" event
    std::vector<uint8_t> question;
    append_text(question, "How many would you like?");
    append_tag(question, 0x00, 32);  // the choices go here
    std::vector<uint8_t> thanks;
    append_text(thanks, "Thank you!");
    std::vector<uint8_t> poor;
    append_text(poor, "You don't have enough Rupees.");
    std::vector<uint8_t> full;
    append_text(full, "You don't have room for any of these.");
    std::vector<uint8_t> overflow;
    append_text(overflow, "That's more than you can carry.\nWill you buy it anyway?");
    append_tag(overflow, 0x00, 32);
    std::vector<uint8_t> sure;
    append_text(sure, "Are you sure? Don't be mad when you're\novercharged for stuff you can't carry!");
    append_tag(sure, 0x00, 32);
    std::vector<uint8_t> yesNo;
    append_tag(yesNo, 0x00, 8, {1});  // two-way choice
    append_text(yesNo, "Yes\n");
    append_tag(yesNo, 0x00, 8, {0});
    append_text(yesNo, "No");

    messages.ready = register_text(group, details, talk, messages.details) == MOD_OK &&
                     register_text(group, question, talk, messages.question) == MOD_OK &&
                     register_text(group, thanks, talk, messages.thanks) == MOD_OK &&
                     register_text(group, poor, talk, messages.poor) == MOD_OK &&
                     register_text(group, full, talk, messages.full) == MOD_OK &&
                     register_text(group, overflow, talk, messages.overflow) == MOD_OK &&
                     register_text(group, sure, talk, messages.sure) == MOD_OK &&
                     register_text(
                         group, yesNo, message_entry(MESSAGE_DRAW_INSTANT), messages.yesNo) == MOD_OK;
    return messages.ready ? &messages : nullptr;
}

FlowNodeData event_node(uint8_t event, uint16_t nextEdge, uint32_t params) {
    FlowNodeData node{};
    node.bytes[0] = NODETYPE_EVENT_e;
    node.bytes[1] = event;
    write_be_u16(node.bytes + 2, nextEdge);
    node.bytes[4] = static_cast<uint8_t>(params >> 24);
    node.bytes[5] = static_cast<uint8_t>(params >> 16);
    node.bytes[6] = static_cast<uint8_t>(params >> 8);
    node.bytes[7] = static_cast<uint8_t>(params);
    return node;
}

FlowNodeData branch_node(uint16_t query, uint8_t results, uint16_t param, uint16_t firstEdge) {
    FlowNodeData node{};
    node.bytes[0] = NODETYPE_BRANCH_e;
    node.bytes[1] = results;
    write_be_u16(node.bytes + 2, query);
    write_be_u16(node.bytes + 4, param);
    write_be_u16(node.bytes + 6, firstEdge);
    return node;
}

ModResult build_offer_flow(size_t offerIndex, AmmoOffer& offer) {
    const AmmoMessages* messages = ammo_messages_for(static_cast<uint16_t>(offer.group));
    if (messages == nullptr) {
        return MOD_ERROR;
    }
    const uint16_t group = static_cast<uint16_t>(offer.group);
    const AmmoKind kind = offer.item.kind;
    const Capacities caps = capacities_for(kind);
    // The pack choices for each capacity; they depend on this shop's usual amount.
    RegisteredText options[kMaxCapacities];
    for (int c = 0; c < caps.count; ++c) {
        int packs[kPackCount];
        packs_for(caps.values[c], offer.item.quantity, packs);
        std::vector<uint8_t> text;
        for (int i = 0; i < kPackCount; ++i) {
            append_tag(text, 0x00, 9, {uint8_t(i == 0 ? 1 : 0)});
            char line[48];
            std::snprintf(line, sizeof(line), "%d %s%s", packs[i], ammo_unit(kind),
                i + 1 < kPackCount ? "\n" : "");
            append_text(text, line);
        }
        if (register_text(group, text, message_entry(MESSAGE_DRAW_INSTANT), options[c]) != MOD_OK) {
            return MOD_ERROR;
        }
        offer.capacities[c] = caps.values[c];
        offer.options[c] = options[c].handle;
    }
    ModResult result = svc_flow->begin_graph(mod_ctx, group, &offer.graph);
    if (result != MOD_OK) {
        return result;
    }

    // DETAILS > CAPACITY > SELECT_c > QUESTION_c > OPTIONS_c > CHOICE > CHECK_i > PAY_i > THANKS
    // The game only shows choices when the question is followed directly by the choice
    // message, so the capacity branch comes first and each capacity gets its own question.
    // A pack that doesn't fit asks "buy it anyway?" and "are you sure?" (OVER_*, SURE_*), then
    // charges in full and hands over what fits.
    enum { DETAILS, CAPACITY, SELECT, QUESTION = SELECT + kMaxCapacities,
        OPTIONS = QUESTION + kMaxCapacities, CHOICE = OPTIONS + kMaxCapacities, CHECK,
        PAY = CHECK + kPackCount, THANKS = PAY + kPackCount, POOR, FULL, OVER_SELECT, OVER_ASK,
        OVER_OPTIONS, OVER_CHOICE, SURE_SELECT, SURE_ASK, SURE_OPTIONS, SURE_CHOICE, OVER_PAY,
        NODE_COUNT };
    uint16_t n[NODE_COUNT] = {};
    for (int i = 0; i < NODE_COUNT && result == MOD_OK; ++i) {
        result = svc_flow->allocate_node(mod_ctx, offer.graph, &n[i]);
    }

    uint16_t eBegin = 0, eCapacity = 0, eChoice = 0, ePay = 0;
    uint16_t eOverSelect = 0, eOverChoice = 0, eSureSelect = 0, eSureChoice = 0;
    uint16_t eSelect[kMaxCapacities] = {};
    uint16_t eCheck[kPackCount] = {};
    const auto edges = [&](std::initializer_list<uint16_t> targets, uint16_t& out) {
        if (result == MOD_OK) {
            result = svc_flow->add_edges(mod_ctx, offer.graph, targets.begin(),
                static_cast<uint16_t>(targets.size()), &out);
        }
    };
    edges({n[DETAILS]}, eBegin);
    edges({n[SELECT], n[SELECT + 1], n[SELECT + 2]}, eCapacity);
    for (int c = 0; c < kMaxCapacities; ++c) {
        edges({n[QUESTION + c]}, eSelect[c]);
    }
    edges({n[CHECK], n[CHECK + 1], n[CHECK + 2], kEndNode}, eChoice);  // B cancels
    for (int i = 0; i < kPackCount; ++i) {
        edges({n[PAY + i], n[POOR], n[OVER_SELECT], n[FULL]}, eCheck[i]);
    }
    edges({n[THANKS]}, ePay);
    edges({n[OVER_ASK]}, eOverSelect);
    edges({n[SURE_SELECT], kEndNode}, eOverChoice);
    edges({n[SURE_ASK]}, eSureSelect);
    edges({n[OVER_PAY], kEndNode}, eSureChoice);

    FlowNodeData nodes[NODE_COUNT] = {};
    nodes[DETAILS] = message_node(messages->details.id, n[CAPACITY]);
    nodes[CAPACITY] = branch_node(g_queryCapacity, static_cast<uint8_t>(caps.count), 0, eCapacity);
    for (int c = 0; c < kMaxCapacities; ++c) {
        // Unused capacity slots still get valid nodes.
        const int used = std::min(c, caps.count - 1);
        nodes[SELECT + c] = event_node(FLOW_EVENT_SELECT_VERTICAL, eSelect[c], 4);  // B: none
        nodes[QUESTION + c] = message_node(messages->question.id, n[OPTIONS + c]);
        nodes[OPTIONS + c] = message_node(options[used].id, n[CHOICE]);
    }
    nodes[CHOICE] = branch_node(FLOW_QUERY_SELECT_3_CANCEL, 4, 0, eChoice);
    for (int i = 0; i < kPackCount; ++i) {
        nodes[CHECK + i] = branch_node(g_queryCheck, 4, static_cast<uint16_t>(i), eCheck[i]);
        nodes[PAY + i] = event_node(g_eventPay, ePay, uint32_t(i) << 24);
    }
    nodes[THANKS] = message_node(messages->thanks.id, kEndNode);
    nodes[POOR] = message_node(messages->poor.id, kEndNode);
    nodes[FULL] = message_node(messages->full.id, kEndNode);
    // Yes/No questions; B picks "No".
    nodes[OVER_SELECT] = event_node(FLOW_EVENT_SELECT_VERTICAL, eOverSelect, 2);
    nodes[OVER_ASK] = message_node(messages->overflow.id, n[OVER_OPTIONS]);
    nodes[OVER_OPTIONS] = message_node(messages->yesNo.id, n[OVER_CHOICE]);
    nodes[OVER_CHOICE] = branch_node(FLOW_QUERY_SELECT_2, 2, 0, eOverChoice);
    nodes[SURE_SELECT] = event_node(FLOW_EVENT_SELECT_VERTICAL, eSureSelect, 2);
    nodes[SURE_ASK] = message_node(messages->sure.id, n[SURE_OPTIONS]);
    nodes[SURE_OPTIONS] = message_node(messages->yesNo.id, n[SURE_CHOICE]);
    nodes[SURE_CHOICE] = branch_node(FLOW_QUERY_SELECT_2, 2, 0, eSureChoice);
    nodes[OVER_PAY] = event_node(g_eventPay, ePay, 0xFFu << 24);  // the pack last checked
    for (int i = 0; i < NODE_COUNT && result == MOD_OK; ++i) {
        result = svc_flow->fill_node(mod_ctx, offer.graph, n[i], &nodes[i]);
    }
    // The vanilla purchase flow now starts with our "begin" event, which leads into the talk.
    // Hovering the item runs a different vanilla flow, so its description is untouched.
    const FlowNodeData begin = event_node(g_eventBegin, eBegin, uint32_t(offerIndex) << 24);
    if (result == MOD_OK) {
        result = svc_flow->patch_node(mod_ctx, offer.graph, offer.startNode, &begin);
    }
    if (result == MOD_OK) {
        result = svc_flow->commit_graph(mod_ctx, offer.graph);
    }
    if (result != MOD_OK) {
        svc_flow->remove_graph(mod_ctx, offer.graph);
        offer.graph = 0;
        return result;
    }
    offer.ready = true;
    return MOD_OK;
}

// Finds or builds the purchase talk for a shop item; null leaves the item vanilla.
// Cheap enough to ask every frame: only the quiver you carry is compared. Its size changes when
// you get a new quiver or another mod's setting changes, and either way the talk is made again.
bool same_capacities(const AmmoOffer& offer) {
    return offer.item.kind != AMMO_ARROWS ||
           offer.capacities[capacity_index(AMMO_ARROWS)] == current_capacity(AMMO_ARROWS);
}

void forget_offer_flow(AmmoOffer& offer) {
    if (offer.graph != 0) {
        svc_flow->remove_graph(mod_ctx, offer.graph);
        offer.graph = 0;
    }
    for (MessageHandle& handle : offer.options) {
        if (handle != 0) {
            svc_message->remove_message(mod_ctx, handle);
            handle = 0;
        }
    }
    offer.ready = false;
}

const AmmoOffer* offer_for(s16 group, uint16_t nativeFlow, uint8_t itemNo) {
    if (!g_ammoFlowsAvailable || group < 0 || group >= kGroupCount) {
        return nullptr;
    }
    for (size_t i = 0; i < kMaxOffers; ++i) {
        AmmoOffer& offer = g_offers[i];
        if (!offer.used || offer.group != group || offer.nativeFlow != nativeFlow ||
            offer.itemNo != itemNo)
        {
            continue;
        }
        if (offer.ready && !dComIfGp_event_runCheck() && !same_capacities(offer)) {
            // The quiver sizes changed since this talk was made: make it again.
            forget_offer_flow(offer);
            if (build_offer_flow(i, offer) != MOD_OK) {
                svc_log->warn(mod_ctx, "could not update the pack choice for a shop item");
            }
        }
        return offer.ready ? &offer : nullptr;
    }
    for (size_t i = 0; i < kMaxOffers; ++i) {
        AmmoOffer& offer = g_offers[i];
        if (offer.used) {
            continue;
        }
        offer.used = true;
        offer.group = group;
        offer.nativeFlow = nativeFlow;
        offer.itemNo = itemNo;
        if (!ammo_item(itemNo, offer.item) ||
            !native_flow_price(nativeFlow, offer.item.quantity, offer.price, offer.item.quantity,
                offer.startNode))
        {
            char message[96];
            std::snprintf(message, sizeof(message),
                "shop item %d (talk %d) kept vanilla: no price or amount found", int(itemNo),
                int(nativeFlow));
            svc_log->info(mod_ctx, message);
            return nullptr;  // not a plain purchase we understand: stay vanilla
        }
        if (build_offer_flow(i, offer) != MOD_OK) {
            svc_log->warn(mod_ctx, "could not add the pack choice for a shop item");
            return nullptr;
        }
        return &offer;
    }
    return nullptr;
}

void quote(const AmmoOffer& offer) {
    g_quote = AmmoQuote{};
    g_quote.offer = &offer;
    const AmmoKind kind = offer.item.kind;
    g_quote.capacityIndex = capacity_index(kind);
    packs_for(capacities_for(kind).values[g_quote.capacityIndex], offer.item.quantity,
        g_quote.amount);

    for (int i = 0; i < kPackCount; ++i) {
        const int amount = g_quote.amount[i];
        // The vanilla price per arrow or bomb times the pack size and the multiplier, rounded
        // once at the end, half up (10.45 is 10, 10.50 is 11), like every other price.
        const int64_t exact = int64_t(offer.price) * amount * multiplier_percent();
        const int64_t divisor = int64_t(offer.item.quantity) * 100;
        g_quote.price[i] = (exact + divisor / 2) / divisor;
        if (kind == AMMO_ARROWS) {
            const int room = int(dComIfGs_getArrowMax()) - int(dComIfGs_getArrowNum()) -
                             int(dComIfGp_getItemArrowNumCount());
            g_quote.fits[i] = amount <= room;
            g_quote.overflowRoom[i] = std::max(room, 0);
            g_quote.canOverflow[i] = true;
            continue;
        }
        // A bag that already holds this kind of bomb and has room, else an empty bag.
        const u8 bombItem = bomb_item_for(kind);
        const int max = dComIfGs_getBombMax(bombItem);
        for (int bag = 0; bag < 3 && !g_quote.fits[i]; ++bag) {
            if (dComIfGs_getItem(SLOT_15 + bag, false) != bombItem) {
                continue;
            }
            const int room = max - int(dComIfGs_getBombNum(static_cast<u8>(bag))) -
                             int(dComIfGp_getItemBombNumCount(static_cast<u8>(bag)));
            if (amount <= room) {
                g_quote.bag[i] = bag;
                g_quote.fits[i] = true;
            }
        }
        for (int bag = 0; bag < 3 && !g_quote.fits[i]; ++bag) {
            if (dComIfGs_getItem(SLOT_15 + bag, false) == dItemNo_BOMB_BAG_LV1_e &&
                amount <= max)
            {
                g_quote.bag[i] = bag;
                g_quote.emptyBag[i] = true;
                g_quote.fits[i] = true;
            }
        }
        // Bought anyway: the bag of this kind with the most room, or an empty bag.
        for (int bag = 0; bag < 3 && !g_quote.fits[i]; ++bag) {
            const u8 held = dComIfGs_getItem(SLOT_15 + bag, false);
            int room = -1;
            if (held == bombItem) {
                room = max - int(dComIfGs_getBombNum(static_cast<u8>(bag))) -
                       int(dComIfGp_getItemBombNumCount(static_cast<u8>(bag)));
            } else if (held == dItemNo_BOMB_BAG_LV1_e) {
                room = max;
            }
            if (room >= 0 && (!g_quote.canOverflow[i] || room > g_quote.overflowRoom[i])) {
                g_quote.canOverflow[i] = true;
                g_quote.overflowRoom[i] = std::max(room, 0);
                g_quote.overflowBag[i] = bag;
                g_quote.overflowEmptyBag[i] = held == dItemNo_BOMB_BAG_LV1_e;
            }
        }
    }
}

// Custom flow event: work out the packs and put their prices in the details message.
void on_ammo_begin(ModContext*, const FlowEventContext* event, void*) {
    const size_t index = event->parameters[0];
    if (index >= kMaxOffers || !g_offers[index].ready) {
        return;
    }
    const AmmoOffer& offer = g_offers[index];
    quote(offer);

    char text[200];
    const char* unit = ammo_unit(offer.item.kind);
    std::snprintf(text, sizeof(text), "%d %s: %lld Rupees\n%d %s: %lld Rupees\n%d %s: %lld Rupees",
        g_quote.amount[0], unit, (long long)g_quote.price[0], g_quote.amount[1], unit,
        (long long)g_quote.price[1], g_quote.amount[2], unit, (long long)g_quote.price[2]);
    dMsgObject_getMsgObjectClass()->setWordLocal(text);
}

// Custom flow query: which set of pack choices to show (the capacity the player has).
uint16_t on_ammo_capacity(ModContext*, const FlowQueryContext*, void*) {
    return static_cast<uint16_t>(g_quote.capacityIndex);
}

// Custom flow query for pack [param]: 0 can buy, 1 not enough rupees, 2 doesn't fit (but can be
// bought anyway), 3 nowhere to put it.
uint16_t on_ammo_check(ModContext*, const FlowQueryContext* query, void*) {
    const int pack = query->parameter;
    if (g_quote.offer == nullptr || pack < 0 || pack >= kPackCount) {
        return 3;
    }
    g_quote.selected = pack;
    if (!g_quote.fits[pack] && !g_quote.canOverflow[pack]) {
        return 3;
    }
    if (dComIfGs_getRupee() < g_quote.price[pack]) {
        return 1;
    }
    return g_quote.fits[pack] ? 0 : 2;
}

// Custom flow event: take the rupees and hand over pack [param] (0xFF: the pack last checked,
// bought anyway, so only what fits is handed over).
void on_ammo_pay(ModContext*, const FlowEventContext* event, void*) {
    const bool anyway = event->parameters[0] == 0xFF;
    const int pack = anyway ? g_quote.selected : event->parameters[0];
    if (g_quote.offer == nullptr || pack < 0 || pack >= kPackCount) {
        return;
    }
    const bool fits = g_quote.fits[pack];
    if (!fits && !(anyway && g_quote.canOverflow[pack])) {
        return;
    }
    dComIfGp_setItemRupeeCount(static_cast<s32>(-g_quote.price[pack]));
    const AmmoKind kind = g_quote.offer->item.kind;
    const int amount = fits ? g_quote.amount[pack] : g_quote.overflowRoom[pack];
    const int bag = fits ? g_quote.bag[pack] : g_quote.overflowBag[pack];
    const bool emptyBag = fits ? g_quote.emptyBag[pack] : g_quote.overflowEmptyBag[pack];
    if (kind == AMMO_ARROWS) {
        if (amount > 0) {
            dComIfGp_setItemArrowNumCount(static_cast<s16>(amount));
        }
    } else if (bag >= 0 && amount > 0) {
        if (emptyBag) {
            dComIfGs_setItem(SLOT_15 + bag, bomb_item_for(kind));
        }
        dComIfGp_setItemBombNumCount(static_cast<u8>(bag), static_cast<s16>(amount));
    }
    g_quote = AmmoQuote{};
}

ModResult register_ammo_flow_callbacks() {
    ModResult result =
        svc_flow->register_event(mod_ctx, "ammo begin", on_ammo_begin, nullptr, &g_eventBegin);
    if (result == MOD_OK) {
        result = svc_flow->register_event(mod_ctx, "ammo pay", on_ammo_pay, nullptr, &g_eventPay);
    }
    if (result == MOD_OK) {
        result =
            svc_flow->register_query(mod_ctx, "ammo check", on_ammo_check, nullptr, &g_queryCheck);
    }
    if (result == MOD_OK) {
        result = svc_flow->register_query(
            mod_ctx, "ammo capacity", on_ammo_capacity, nullptr, &g_queryCapacity);
    }
    g_ammoFlowsAvailable = result == MOD_OK;
    return result;
}

// ---------------------------------------------------------------------------------------------
// Prices in dialogue
// ---------------------------------------------------------------------------------------------

// Every English message that names a price (see tools/price_messages.py). When one is shown, its
// prices are rewritten to the multiplied amount, so the text always matches the current setting.
struct PriceMessage {
    uint16_t group;
    uint16_t id;
};
constexpr PriceMessage kPriceMessages[] = {
#include "price_messages.inc"
};

ConfigVarHandle g_cvarTextPrices = 0;

bool text_prices_enabled() {
    bool value = true;
    return g_cvarTextPrices == 0 ||
           svc_config->get_bool(mod_ctx, g_cvarTextPrices, &value) != MOD_OK || value;
}

bool is_digit(uint8_t c) {
    return c >= '0' && c <= '9';
}

bool is_alnum(uint8_t c) {
    const uint8_t lower = c | 0x20;
    return is_digit(c) || (lower >= 'a' && lower <= 'z');
}

bool is_word(uint8_t c) {
    return is_alnum(c) || c == '_';
}

// Words just before a number that mean it isn't something you pay: prizes, rewards, winnings,
// compensation, or how many rupees you hold.
bool payout_context(const std::vector<uint8_t>& plain) {
    const size_t start = plain.size() > 30 ? plain.size() - 30 : 0;
    std::string tail;
    for (size_t i = start; i < plain.size(); ++i) {
        const uint8_t c = plain[i];
        tail.push_back(static_cast<char>(c >= 'A' && c <= 'Z' ? c | 0x20 : c));
    }
    const auto boundary_before = [&](size_t at) {
        return at == 0 || !is_word(static_cast<uint8_t>(tail[at - 1]));
    };
    const auto boundary_after = [&](size_t end) {
        return end >= tail.size() || !is_word(static_cast<uint8_t>(tail[end]));
    };
    for (size_t at = tail.find("win"); at != std::string::npos; at = tail.find("win", at + 1)) {
        if (boundary_before(at)) {
            return true;
        }
    }
    for (size_t at = tail.find("won"); at != std::string::npos; at = tail.find("won", at + 1)) {
        if (boundary_before(at) && boundary_after(at + 3)) {
            return true;
        }
    }
    for (const char* word : {"prize", "compensation", "you got", "held", "hold", "reward"}) {
        if (tail.find(word) != std::string::npos) {
            return true;
        }
    }
    return false;
}

void append_number(std::vector<uint8_t>& out, int64_t value) {
    char digits[32];
    const int count = std::snprintf(digits, sizeof(digits), "%lld", static_cast<long long>(value));
    for (int i = 0; i < count; ++i) {
        if (i > 0 && (count - i) % 3 == 0) {
            out.push_back(',');
        }
        out.push_back(static_cast<uint8_t>(digits[i]));
    }
}

// Hena's Rollgoal messages name the prize ("you win 10 Rupees"); it shows what a win really pays
// (see on_rupee_count_pre).
int64_t rollgoal_prize(int64_t vanilla);
constexpr uint16_t kRollgoalGroup = 7;
constexpr uint16_t kRollgoalPrizeMessages[] = {8156, 8161, 8170, 8217, 8223, 8224};

bool rollgoal_prize_message(const MessageOverrideContext* message) {
    return message->group == kRollgoalGroup &&
           std::find(std::begin(kRollgoalPrizeMessages), std::end(kRollgoalPrizeMessages),
               message->message_id) != std::end(kRollgoalPrizeMessages);
}

// A number is a price when it's shown in orange or followed by "Rupee(s)", and isn't 1,000 or
// more (those are donation goals and the like) or part of a word.
bool armor_special_text(const MessageOverrideContext* message, MessageTextData* outText);

bool on_price_text(
    ModContext*, const MessageOverrideContext* message, MessageTextData* outText, void*) {
    if (message == nullptr || outText == nullptr || message->original_text == nullptr) {
        return false;
    }
    if (armor_special_text(message, outText)) {
        return true;
    }
    if (!text_prices_enabled()) {
        return false;
    }
    const bool prizes = rollgoal_prize_message(message);
    if (multiplier_percent() == 100 && !(prizes && rollgoal_prize(10) != 10)) {
        return false;
    }
    const uint8_t* text = message->original_text;
    const size_t size = message->original_text_size;
    static std::vector<uint8_t> out;
    out.clear();
    out.reserve(size + 16);
    std::vector<uint8_t> plain;
    uint8_t color = 0;
    bool changed = false;
    size_t i = 0;
    while (i < size && text[i] != 0) {
        const uint8_t c = text[i];
        if (c == 0x1A) {
            const size_t length = i + 1 < size ? text[i + 1] : 0;
            if (length < 5 || i + length > size) {
                return false;
            }
            if (length == 6 && text[i + 2] == 0xFF && text[i + 3] == 0 && text[i + 4] == 0) {
                color = text[i + 5];
            }
            out.insert(out.end(), text + i, text + i + length);
            i += length;
            continue;
        }
        if (!is_digit(c) || (!plain.empty() && is_alnum(plain.back()))) {
            plain.push_back(c);
            out.push_back(c);
            ++i;
            continue;
        }
        size_t end = i;
        bool comma = false;
        int64_t value = 0;
        while (end < size && (is_digit(text[end]) ||
                                 (text[end] == ',' && end + 1 < size && is_digit(text[end + 1]))))
        {
            if (text[end] == ',') {
                comma = true;
            } else if (value < 100000000) {
                value = value * 10 + (text[end] - '0');
            }
            ++end;
        }
        // What follows, skipping tags and any spaces, line breaks or dash in between.
        char follow[7] = {};
        size_t followCount = 0;
        for (size_t k = end; k < size && text[k] != 0 && followCount < 6;) {
            if (text[k] == 0x1A) {
                k += k + 1 < size && text[k + 1] >= 5 ? text[k + 1] : size;
                continue;
            }
            if (followCount == 0 && (text[k] == ' ' || text[k] == '\n' || text[k] == '-')) {
                ++k;
                continue;
            }
            follow[followCount++] = static_cast<char>(text[k++]);
        }
        const bool rupee = std::strncmp(follow, "Rupee", 5) == 0;
        if ((color == 6 || rupee) && !comma && !payout_context(plain)) {
            append_number(out, scale(value));
            changed = true;
        } else if (prizes && rupee && !comma) {
            append_number(out, rollgoal_prize(value));
            changed = true;
        } else {
            out.insert(out.end(), text + i, text + end);
        }
        plain.insert(plain.end(), text + i, text + end);
        i = end;
    }
    if (!changed) {
        return false;
    }
    out.push_back(0);
    outText->text = out.data();
    outText->text_size = out.size();
    return true;
}

// Japanese text (Shift-JIS) writes prices in full-width digits, with no thousands separator, in
// orange or followed by ルピー. The same messages name prices in Japanese as in English.
constexpr uint8_t kSjisRupee[] = {0x83, 0x8B, 0x83, 0x73, 0x81, 0x5B};  // ルピー

bool is_sjis_lead(uint8_t c) {
    return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC);
}

// The full-width digit at p (0 to 9), or -1.
int sjis_digit(const uint8_t* p, size_t left) {
    return left >= 2 && p[0] == 0x82 && p[1] >= 0x4F && p[1] <= 0x58 ? p[1] - 0x4F : -1;
}

void append_sjis_number(std::vector<uint8_t>& out, int64_t value) {
    char digits[32];
    const int count = std::snprintf(digits, sizeof(digits), "%lld", static_cast<long long>(value));
    for (int i = 0; i < count; ++i) {
        out.push_back(0x82);
        out.push_back(static_cast<uint8_t>(0x4F + (digits[i] - '0')));
    }
}

bool on_price_text_japanese(
    ModContext*, const MessageOverrideContext* message, MessageTextData* outText, void*) {
    if (message == nullptr || outText == nullptr || message->original_text == nullptr ||
        multiplier_percent() == 100 || !text_prices_enabled())
    {
        return false;
    }
    const uint8_t* text = message->original_text;
    const size_t size = message->original_text_size;
    static std::vector<uint8_t> out;
    out.clear();
    out.reserve(size + 16);
    uint8_t color = 0;
    bool changed = false;
    size_t i = 0;
    while (i < size && text[i] != 0) {
        const uint8_t c = text[i];
        if (c == 0x1A) {
            const size_t length = i + 1 < size ? text[i + 1] : 0;
            if (length < 5 || i + length > size) {
                return false;
            }
            if (length == 6 && text[i + 2] == 0xFF && text[i + 3] == 0 && text[i + 4] == 0) {
                color = text[i + 5];
            }
            out.insert(out.end(), text + i, text + i + length);
            i += length;
            continue;
        }
        if (sjis_digit(text + i, size - i) < 0) {
            const size_t step = is_sjis_lead(c) && i + 1 < size ? 2 : 1;
            out.insert(out.end(), text + i, text + i + step);
            i += step;
            continue;
        }
        size_t end = i;
        int64_t value = 0;
        for (int d; (d = sjis_digit(text + end, size - end)) >= 0; end += 2) {
            if (value < 100000000) {
                value = value * 10 + d;
            }
        }
        // ルピー right after the number, skipping tags.
        size_t k = end;
        while (k + 1 < size && text[k] == 0x1A && text[k + 1] >= 5) {
            k += text[k + 1];
        }
        const bool rupee =
            k + sizeof(kSjisRupee) <= size && std::memcmp(text + k, kSjisRupee, sizeof(kSjisRupee)) == 0;
        if ((color == 6 || rupee) && value < 1000) {
            append_sjis_number(out, scale(value));
            changed = true;
        } else {
            out.insert(out.end(), text + i, text + end);
        }
        i = end;
    }
    if (!changed) {
        return false;
    }
    out.push_back(0);
    outText->text = out.data();
    outText->text_size = out.size();
    return true;
}

// English and Japanese: the price list was made from the English messages, and the Japanese
// ones name the same prices. Other languages put their numbers elsewhere.
void register_price_text() {
    int failed = 0;
    for (const PriceMessage& entry : kPriceMessages) {
        MessageOverrideHandle handle = 0;
        if (svc_message->override_message_fn(mod_ctx, entry.group, entry.id,
                MESSAGE_LANGUAGE_ENGLISH, on_price_text, nullptr, &handle) != MOD_OK)
        {
            ++failed;
        }
        svc_message->override_message_fn(mod_ctx, entry.group, entry.id,
            MESSAGE_LANGUAGE_JAPANESE, on_price_text_japanese, nullptr, &handle);
    }
    for (uint16_t id : kRollgoalPrizeMessages) {  // the ones that name only a prize
        if (std::none_of(std::begin(kPriceMessages), std::end(kPriceMessages),
                [&](const PriceMessage& entry) {
                    return entry.group == kRollgoalGroup && entry.id == id;
                }))
        {
            MessageOverrideHandle handle = 0;
            svc_message->override_message_fn(mod_ctx, kRollgoalGroup, id,
                MESSAGE_LANGUAGE_ENGLISH, on_price_text, nullptr, &handle);
        }
    }
    if (failed > 0) {
        char message[96];
        std::snprintf(message, sizeof(message), "%d of %d price messages could not be updated",
            failed, int(std::size(kPriceMessages)));
        svc_log->warn(mod_ctx, message);
    }
}

// ---------------------------------------------------------------------------------------------
// Capacities in text
// ---------------------------------------------------------------------------------------------

// The unlock messages and gear menu descriptions name the vanilla capacities: wallets 300 / 600 /
// 1,000, quivers 30 / 60 / 100 and 50 slingshot pellets. When something changes a capacity
// (Dusklight's Bigger Wallets option, or a mod such as Custom Capacities), the number is rewritten
// to whatever the game reports, so the text follows the setting as it changes.
enum CapacityKind : uint8_t { CAPACITY_WALLET, CAPACITY_QUIVER, CAPACITY_PELLETS };

struct CapacityMessage {
    uint16_t id;
    CapacityKind kind;
    uint8_t tier;         // 0 = starting wallet or quiver, 1 = big, 2 = giant
    const char* vanilla;  // the number as the English text writes it
};
constexpr CapacityMessage kCapacityMessages[] = {
    {154, CAPACITY_WALLET, BIG_WALLET, "600"},     // You got the big wallet!
    {155, CAPACITY_WALLET, GIANT_WALLET, "1,000"}, // You got the giant wallet!
    {665, CAPACITY_WALLET, WALLET, "300"},         // gear menu: Wallet
    {666, CAPACITY_WALLET, BIG_WALLET, "600"},     // gear menu: Big Wallet
    {667, CAPACITY_WALLET, GIANT_WALLET, "1,000"}, // gear menu: Giant Wallet
    {168, CAPACITY_QUIVER, 0, "30"},               // You got the Hero's Bow!
    {4367, CAPACITY_QUIVER, 0, "30"},              // You got the Hero's Bow! (other controls)
    {186, CAPACITY_QUIVER, 1, "60"},               // You got the big quiver!
    {187, CAPACITY_QUIVER, 2, "100"},              // You got the giant quiver!
    {697, CAPACITY_QUIVER, 0, "30"},               // gear menu: Quiver
    {698, CAPACITY_QUIVER, 1, "60"},               // gear menu: Big Quiver
    {699, CAPACITY_QUIVER, 2, "100"},              // gear menu: Giant Quiver
    {176, CAPACITY_PELLETS, 0, "50"},              // You got the slingshot!
    {4375, CAPACITY_PELLETS, 0, "50"},             // You got the slingshot! (other controls)
    {688, CAPACITY_PELLETS, 0, "50"},              // item menu: Slingshot
    {4675, CAPACITY_PELLETS, 0, "50"},             // item menu: Slingshot (other controls)
};

int wallet_capacity(uint8_t walletSize) {
    dSv_player_status_a_c status{};
    status.setWalletSize(walletSize);
    return status.getRupeeMax();
}

// The item wheel asks for the pellet limit through the slot that holds the slingshot.
int pellet_capacity() {
    for (int slot = 0; slot < 24; ++slot) {
        if (dComIfGs_getItem(slot, false) == dItemNo_PACHINKO_e) {
            alignas(16) static unsigned char ring[sizeof(dMenu_Ring_c)];
            return reinterpret_cast<dMenu_Ring_c*>(ring)->getItemMaxNum(static_cast<u8>(slot));
        }
    }
    return dComIfGs_getPachinkoMax();
}

int capacity_for(const CapacityMessage& entry) {
    switch (entry.kind) {
    case CAPACITY_WALLET: return wallet_capacity(entry.tier);
    case CAPACITY_QUIVER: return quiver_capacity(entry.tier);
    case CAPACITY_PELLETS: return pellet_capacity();
    }
    return 0;
}

// Rewrites the first standalone `vanilla` number in a message to `value`, leaving control tags
// alone. Returns false when nothing changes.
bool replace_number(const MessageOverrideContext* message, const char* vanilla, int64_t value,
    MessageTextData* outText) {
    if (message == nullptr || outText == nullptr || message->original_text == nullptr ||
        vanilla == nullptr || value < 0)
    {
        return false;
    }
    const uint8_t* text = message->original_text;
    const size_t size = message->original_text_size;
    const size_t length = std::strlen(vanilla);
    std::vector<uint8_t> formatted;
    append_number(formatted, static_cast<int>(value));
    if (formatted.size() == length && std::memcmp(formatted.data(), vanilla, length) == 0) {
        return false;  // the vanilla number: nothing to change
    }
    static std::vector<uint8_t> out;
    out.clear();
    for (size_t i = 0; i < size && text[i] != 0;) {
        if (text[i] == 0x1A) {
            const size_t tag = i + 1 < size ? text[i + 1] : 0;
            if (tag < 5 || i + tag > size) {
                return false;
            }
            out.insert(out.end(), text + i, text + i + tag);
            i += tag;
            continue;
        }
        const bool match = i + length <= size && std::memcmp(text + i, vanilla, length) == 0 &&
                           (i == 0 || !is_alnum(text[i - 1])) &&
                           (i + length >= size || !is_alnum(text[i + length]));
        if (match) {
            out.insert(out.end(), formatted.begin(), formatted.end());
            out.insert(out.end(), text + i + length, text + size);
            if (out.back() != 0) {
                out.push_back(0);
            }
            outText->text = out.data();
            outText->text_size = out.size();
            return true;
        }
        out.push_back(text[i++]);
    }
    return false;
}

bool on_capacity_text(
    ModContext*, const MessageOverrideContext* message, MessageTextData* outText, void* userData) {
    const auto* entry = static_cast<const CapacityMessage*>(userData);
    if (entry == nullptr) {
        return false;
    }
    const int capacity = capacity_for(*entry);
    return capacity > 0 && replace_number(message, entry->vanilla, capacity, outText);
}

void register_capacity_text() {
    for (const CapacityMessage& entry : kCapacityMessages) {
        MessageOverrideHandle handle = 0;
        if (svc_message->override_message_fn(mod_ctx, 0, entry.id, MESSAGE_LANGUAGE_ENGLISH,
                on_capacity_text, const_cast<CapacityMessage*>(&entry), &handle) != MOD_OK)
        {
            svc_log->warn(mod_ctx, "a capacity message could not be updated");
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Golden bugs
// ---------------------------------------------------------------------------------------------

// Every golden bug in the field runs dInsect_c::Insect_GetDemoMain each frame while it's free (not
// in Agitha's house, not being pulled by the clawshot). Its first step waits for Link to pick the
// bug up, then plays the "You got" scene. Two optional changes hang off that:
// - Catch on hit: a bug hit by the clawshot or the boomerang starts that scene right away.
// - Stay caught: a bug that's already in the collection removes itself instead of waiting to be
//   caught again (vanilla lets you catch it again for a heart).
ConfigVarHandle g_cvarBugCatch = 0;
ConfigVarHandle g_cvarBugGone = 0;

bool config_bool(ConfigVarHandle handle, bool fallback) {
    bool value = fallback;
    return handle == 0 || svc_config->get_bool(mod_ctx, handle, &value) != MOD_OK ? fallback :
                                                                                     value;
}

struct TrackedBug {
    dInsect_c* bug = nullptr;
    fpc_ProcID id = fpcM_ERROR_PROCESS_ID_e;
    bool hit = false;      // brought to Link: caught on its next free frame
    bool carried = false;  // riding the boomerang back to Link
};
constexpr size_t kMaxBugs = 32;
TrackedBug g_bugs[kMaxBugs];

bool bug_alive(const TrackedBug& entry) {
    return entry.bug != nullptr &&
           fopAcM_SearchByID(entry.id) == static_cast<fopAc_ac_c*>(entry.bug);
}

TrackedBug* track_bug(dInsect_c* bug) {
    const fpc_ProcID id = fopAcM_GetID(bug);
    TrackedBug* free = nullptr;
    for (TrackedBug& entry : g_bugs) {
        if (entry.bug == bug && entry.id == id) {
            return &entry;
        }
        if (free == nullptr && !bug_alive(entry)) {
            free = &entry;
        }
    }
    if (free != nullptr) {
        *free = TrackedBug{bug, id, false, false};
    }
    return free;
}

// The start of the vanilla "You got" scene, without waiting for Link to pick the bug up.
void start_bug_catch(dInsect_c* bug) {
    cLib_offBit<u32>(bug->attention_info.flags, fopAc_AttnFlag_CARRY_e);
    fopAcM_cancelHookCarryNow(bug);
    fopAcM_orderItemEvent(bug, 0, 0);
    bug->eventInfo.onCondition(dEvtCnd_CANGETITEM_e);
    bug->m_itemId = fopAcM_createItemForTrBoxDemo(
        &bug->current.pos, bug->m_itemNo, -1, fopAcM_GetRoomNo(bug), nullptr, nullptr);
    bug->m_mode = 1;
    if (dMenu_Insect_c::isCatchNotGiveInsect(bug->m_itemNo)) {
        bug->field_0x585 = 1;
    }
}

// void dInsect_c::Insect_GetDemoMain()
HookAction on_insect_demo_pre(ModContext*, void* args, void*, void*) {
    auto* bug = mods::arg<dInsect_c*>(args, 0);
    if (bug == nullptr || bug->m_mode != 0) {
        return HOOK_CONTINUE;  // the "You got" scene is running
    }
    if (config_bool(g_cvarBugGone, true) && dMenu_Insect_c::isCatchInsect(bug->m_itemNo)) {
        fopAcM_delete(bug);
        return HOOK_SKIP_ORIGINAL;
    }
    TrackedBug* entry = track_bug(bug);
    if (entry != nullptr && entry->hit) {
        entry->hit = false;
        if (config_bool(g_cvarBugCatch, true)) {
            start_bug_catch(bug);
            return HOOK_SKIP_ORIGINAL;
        }
    }
    return HOOK_CONTINUE;
}

// void daPy_boomerangMove_c::initOffset(const cXyz* pos): a bug hit by the boomerang starts riding
// it, and passes its own position.
HookAction on_boomerang_catch_pre(ModContext*, void* args, void*, void*) {
    const auto* pos = mods::arg<const cXyz*>(args, 1);
    for (TrackedBug& entry : g_bugs) {
        if (pos != nullptr && entry.bug != nullptr && pos == &entry.bug->current.pos &&
            bug_alive(entry))
        {
            entry.carried = true;
        }
    }
    return HOOK_CONTINUE;
}

// int daPy_boomerangMove_c::posMove(cXyz*, s16*, fopAc_ac_c*, s16): moves a carried bug with the
// boomerang and returns 0 once the boomerang is back in Link's hand. That's when it's caught.
void on_boomerang_carry_post(ModContext*, void* args, void* retval, void*) {
    const auto* pos = mods::arg<cXyz*>(args, 1);
    if (pos == nullptr || retval == nullptr) {
        return;
    }
    // A return of 1 means the bug is riding the boomerang. That also marks bugs whose
    // initOffset call the compiler inlined, which the hook above can't see.
    const bool riding = *static_cast<int*>(retval) != 0;
    for (TrackedBug& entry : g_bugs) {
        if (entry.bug == nullptr || pos != &entry.bug->current.pos || !bug_alive(entry)) {
            continue;
        }
        if (riding) {
            entry.carried = true;
        } else if (entry.carried) {
            entry.carried = false;
            entry.hit = true;
        }
    }
}

// Each frame: a bug held by the clawshot is marked, and caught once the clawshot lets go.
void watch_bugs() {
    for (TrackedBug& entry : g_bugs) {
        if (bug_alive(entry) && fopAcM_checkHookCarryNow(entry.bug)) {
            entry.hit = true;
        }
    }
}

// Agitha's rewards: in vanilla, a purple Rupee (50) for a single bug and an orange Rupee (100)
// for completing a pair. The "Agitha's rewards" setting picks another pair of Rupee colors; the
// "bug:<insect>" item check is resolved to that Rupee, so she hands over the matching color and
// the game's own "You got" message names the right amount.
struct AgithaRewards {
    uint8_t single;
    uint8_t pair;
    const char* label;
};
constexpr AgithaRewards kAgithaRewards[] = {
    {dItemNo_YELLOW_RUPEE_e, dItemNo_RED_RUPEE_e, "Yellow (10) / Red (20)"},
    {dItemNo_RED_RUPEE_e, dItemNo_PURPLE_RUPEE_e, "Red (20) / Purple (50)"},
    {dItemNo_PURPLE_RUPEE_e, dItemNo_ORANGE_RUPEE_e, "Purple (50) / Orange (100) - vanilla"},
    {dItemNo_ORANGE_RUPEE_e, dItemNo_SILVER_RUPEE_e, "Orange (100) / Silver (200)"},
    {dItemNo_SILVER_RUPEE_e, dItemNo_NOENTRY_19_e, "Silver (200) / Gold (500)"},
};
constexpr int64_t kAgithaVanilla = 2;
ConfigVarHandle g_cvarAgitha = 0;

int64_t config_int(ConfigVarHandle handle, int64_t fallback) {
    int64_t value = fallback;
    return handle == 0 || svc_config->get_int(mod_ctx, handle, &value) != MOD_OK ? fallback :
                                                                                    value;
}

bool on_bug_reward(
    ModContext*, const ItemCheckInfo* info, ItemCheckResolution* outResult, void*) {
    if (info == nullptr || outResult == nullptr || info->name == nullptr ||
        std::strncmp(info->name, ITEM_CHECK_BUG_PREFIX, std::strlen(ITEM_CHECK_BUG_PREFIX)) != 0)
    {
        return false;
    }
    const int64_t choice = config_int(g_cvarAgitha, kAgithaVanilla);
    if (choice == kAgithaVanilla || choice < 0 || choice >= int64_t(std::size(kAgithaRewards))) {
        return false;
    }
    // Only her Rupees: the wallets (and anything another mod already put there) are left alone.
    uint8_t item = dItemNo_NONE_e;
    if (info->current_item == dItemNo_PURPLE_RUPEE_e) {
        item = kAgithaRewards[choice].single;
    } else if (info->current_item == dItemNo_ORANGE_RUPEE_e) {
        item = kAgithaRewards[choice].pair;
    } else {
        return false;
    }
    outResult->item = item;
    outResult->display_item = dItemNo_NONE_e;
    outResult->was_resolved = true;
    return true;
}

// ---------------------------------------------------------------------------------------------
// Gold Rupee
// ---------------------------------------------------------------------------------------------

// A Gold Rupee worth 500, built on item 0x13: an empty "reserved" slot in the item table (its
// handler does nothing and its get message, common message 120, is blank). The magic jars at 0x08
// and 0x09 are left alone for any mod that brings magic back. The Gold Rupee gets the silver
// Rupee's model and size, is tinted gold while it's drawn, and adds 500 Rupees when collected.
constexpr uint8_t kGoldRupee = dItemNo_NOENTRY_19_e;
constexpr int kGoldRupeeValue = 500;
constexpr uint16_t kGoldRupeeMessage = 101 + kGoldRupee;  // get-item messages are 101 + item
constexpr uint8_t kYellowRupeeIconType = 3;              // dMeter2_ItemType: ItemType_YELLOW_RUPEE

// The Rupee model picks its color by posing its color animation on one frame (0 = green ...
// 6 = silver). The Gold Rupee asks for frame 100, past the last key, so the game draws silver
// colors there; any color read from a short animation at exactly that frame is turned gold.
constexpr s8 kGoldTevFrame = 100;
bool g_goldIcon = false;

// The Gold Rupee's colors (picked in game with a test build).
struct Rgb {
    int r, g, b;
};
constexpr Rgb kGoldModel{0x7E, 0x75, 0x40};  // the model's color at mid brightness (luma 128)
constexpr int kGoldLift = 120;  // added to every facet's brightness, so shadows stay gold
constexpr Rgb kGoldIconLight{0xFF, 0xE1, 0x5B};
constexpr Rgb kGoldIconDark{0x9C, 0x86, 0x58};
constexpr Rgb kGoldText{0xEA, 0xEA, 0xA1};

void setup_gold_rupee_item() {
    dItem_data::item_resource[kGoldRupee] = dItem_data::item_resource[dItemNo_SILVER_RUPEE_e];
    dItem_data::item_resource[kGoldRupee].mTevFrm = kGoldTevFrame;
    dItem_data::field_item_res[kGoldRupee] = dItem_data::field_item_res[dItemNo_SILVER_RUPEE_e];
    dItem_data::item_info[kGoldRupee] = dItem_data::item_info[dItemNo_SILVER_RUPEE_e];
}

// void execItemGet(u8, u32, fopAc_ac_c*): every item grant passes through here; the reserved
// slot's own handler does nothing, so the 500 Rupees are added on the way in.
fpc_ProcID g_gengleRupee_fwd();  // defined with the Gengle code below
void g_gengleRupee_clear();

HookAction on_gold_rupee_get_pre(ModContext*, void* args, void*, void*) {
    ++g_itemGetDepth;
    auto* giver = mods::arg<fopAc_ac_c*>(args, 2);
    if (giver != nullptr && mods::arg<u8>(args, 0) == dItemNo_SILVER_RUPEE_e &&
        g_gengleRupee_fwd() != fpcM_ERROR_PROCESS_ID_e &&
        fopAcM_GetID(giver) == g_gengleRupee_fwd())
    {
        mods::arg_ref<u8>(args, 0) = kGoldRupee;
        g_gengleRupee_clear();
    }
    if (mods::arg<u8>(args, 0) == kGoldRupee) {
        dComIfGp_setItemRupeeCount(kGoldRupeeValue);
    }
    return HOOK_CONTINUE;
}

bool is_gold_frame(const J3DAnmTevRegKey* animation) {
    return animation != nullptr && animation->getFrame() == float(kGoldTevFrame) &&
           animation->getFrameMax() < kGoldTevFrame;
}

// The silver Rupee's colors, recolored to gold by brightness: highlights stay bright and the
// shading deepens to a warm gold.
template <typename T>
T gold_channel(int luma, int mid, int lo, int hi) {
    const int value = luma * mid / 128;  // mid is the channel's value at mid brightness
    return static_cast<T>(value < lo ? lo : (value > hi ? hi : value));
}

void on_tev_color_post(ModContext*, void* args, void*, void*) {
    auto* color = mods::arg<GXColorS10*>(args, 2);
    if (color == nullptr || !is_gold_frame(mods::arg<const J3DAnmTevRegKey*>(args, 0))) {
        return;
    }
    // Lift the shadows so the dark facets stay golden instead of turning amber.
    const int luma = kGoldLift + (color->r * 30 + color->g * 59 + color->b * 11) * 88 / 10000;
    color->r = gold_channel<s16>(luma, kGoldModel.r, -1024, 1023);
    color->g = gold_channel<s16>(luma, kGoldModel.g, -1024, 1023);
    color->b = gold_channel<s16>(luma, kGoldModel.b, -1024, 1023);
}

void on_tev_konst_post(ModContext*, void* args, void*, void*) {
    auto* color = mods::arg<GXColor*>(args, 2);
    if (color == nullptr || !is_gold_frame(mods::arg<const J3DAnmTevRegKey*>(args, 0))) {
        return;
    }
    // Lift the shadows so the dark facets stay golden instead of turning amber.
    const int luma = kGoldLift + (color->r * 30 + color->g * 59 + color->b * 11) * 88 / 10000;
    color->r = gold_channel<u8>(luma, kGoldModel.r, 0, 255);
    color->g = gold_channel<u8>(luma, kGoldModel.g, 0, 255);
    color->b = gold_channel<u8>(luma, kGoldModel.b, 0, 255);
}

// u8 dMeter2Info_c::getItemType(u8): the message box icon is drawn as a Rupee (the yellow one's
// layers), and the next set1stColor call recolors its body gold.
void on_item_type_post(ModContext*, void* args, void* retval, void*) {
    if (retval == nullptr) {
        return;
    }
    g_goldIcon = mods::arg<u8>(args, 1) == kGoldRupee;
    if (g_goldIcon) {
        *static_cast<u8*>(retval) = kYellowRupeeIconType;
    }
}

// void dMeter2Info_c::set1stColor(u8, J2DPicture*): the icon's main layer.
void on_icon_color_post(ModContext*, void* args, void*, void*) {
    auto* picture = mods::arg<J2DPicture*>(args, 2);
    if (!g_goldIcon || picture == nullptr || mods::arg<u8>(args, 1) != kYellowRupeeIconType) {
        return;
    }
    g_goldIcon = false;
    // Pale gold, matching the held model.
    picture->setBlackWhite(
        JUtility::TColor(kGoldIconDark.r, kGoldIconDark.g, kGoldIconDark.b, 0x00),
        JUtility::TColor(kGoldIconLight.r, kGoldIconLight.g, kGoldIconLight.b, 0xFF));
}

// void daAlink_c::setGetItemFace(u16) and setGetSubBgm(int): Link's face and the jingle when he
// holds up an item. The Gold Rupee gets the silver Rupee's surprised face and the full item-get
// fanfare of a major item, which is grander than the big-Rupee jingle.
HookAction on_get_item_face_pre(ModContext*, void* args, void*, void*) {
    u16& item = mods::arg_ref<u16>(args, 1);
    if (item == kGoldRupee) {
        item = dItemNo_SILVER_RUPEE_e;
    }
    return HOOK_CONTINUE;
}

HookAction on_get_item_jingle_pre(ModContext*, void* args, void*, void*) {
    int& item = mods::arg_ref<int>(args, 1);
    if (item == kGoldRupee) {
        item = dItemNo_HYLIA_SHIELD_e;  // the full item-get fanfare, like any major item
    }
    return HOOK_CONTINUE;
}

// The held item (daDitem_c) gives orange and silver Rupees a sparkle: started in its first
// action, kept 10 units above the Rupee each frame, removed on delete. The Gold Rupee passes as
// silver for that first action only (the grant happens later, as itself). Its execute and Delete
// can't be hooked on every platform, so the sparkle is moved after each action and removed once
// the item reaches its end action, before it's deleted.
bool g_goldPosing = false;

HookAction on_demo_item_action_pre(ModContext*, void* args, void*, void*) {
    auto* item = mods::arg<daDitem_c*>(args, 0);
    g_goldPosing = item != nullptr && item->m_itemNo == kGoldRupee &&
                   item->mAction == daDitem_c::ACTION_START_e;
    if (g_goldPosing) {
        item->m_itemNo = dItemNo_SILVER_RUPEE_e;
    }
    return HOOK_CONTINUE;
}

void on_demo_item_action_post(ModContext*, void* args, void*, void*) {
    auto* item = mods::arg<daDitem_c*>(args, 0);
    if (g_goldPosing && item != nullptr) {
        item->m_itemNo = kGoldRupee;
    }
    g_goldPosing = false;
    if (item == nullptr || item->m_itemNo != kGoldRupee) {
        return;
    }
    if (item->mAction == daDitem_c::ACTION_END_e) {
        item->field_0x96c.remove();
    } else {
        item->field_0x99c = item->current.pos;
        item->field_0x99c.y += 10.0f;
    }
}

// The message box only knows nine text colors (a fixed table). The Gold Rupee's name uses color 9,
// which the game never uses: while that one color tag is processed, it's drawn as color 7 with
// the game's debug color table switched on for that call only, holding the Gold Rupee's color.
constexpr uint8_t kGoldTextMarker = 9;
constexpr uint8_t kGoldTextSlot = 7;
bool g_goldTextHooked = false;
bool g_goldTextActive = false;
bool g_savedColorDebug = false;

HookAction on_message_color_pre(ModContext*, void* args, void*, void*) {
    u8& color = mods::arg_ref<u8>(args, 1);
    g_goldTextActive = color == kGoldTextMarker;
    if (g_goldTextActive) {
        color = kGoldTextSlot;
        dMsgObject_HIO_c& hio = g_MsgObject_HIO_c;
        g_savedColorDebug = hio.mTextColorDebug;
        hio.mTextColorDebug = true;
        hio.mTextColorUpperR[kGoldTextSlot] = hio.mTextColorLowerR[kGoldTextSlot] = kGoldText.r;
        hio.mTextColorUpperG[kGoldTextSlot] = hio.mTextColorLowerG[kGoldTextSlot] = kGoldText.g;
        hio.mTextColorUpperB[kGoldTextSlot] = hio.mTextColorLowerB[kGoldTextSlot] = kGoldText.b;
    }
    return HOOK_CONTINUE;
}

void on_message_color_post(ModContext*, void*, void*, void*) {
    if (g_goldTextActive) {
        g_MsgObject_HIO_c.mTextColorDebug = g_savedColorDebug;
        g_goldTextActive = false;
    }
}

bool on_gold_rupee_text(
    ModContext*, const MessageOverrideContext*, MessageTextData* outText, void*) {
    if (outText == nullptr) {
        return false;
    }
    static std::vector<uint8_t> text;
    text.clear();  // rebuilt each time so the text color setting applies right away
    {
        append_tag(text, 0, 1);
        append_text(text, "You got a ");
        append_color(text, g_goldTextHooked ? static_cast<MessageTextColor>(kGoldTextMarker) :
                                              MESSAGE_COLOR_YELLOW);
        append_text(text, "gold Rupee (500)");
        append_color(text, MESSAGE_COLOR_DEFAULT);
        append_text(text, "!");
        append_tag(text, 0, 2);
        append_tag(text, 0, 0x36, {0x00, 0x1E});
        text.push_back(0);
    }
    outText->text = text.data();
    outText->text_size = text.size();
    return true;
}

void on_item_get_post(ModContext*, void*, void*, void*) {
    g_itemGetDepth = std::max(0, g_itemGetDepth - 1);
}

ModResult install_gold_rupee() {
    setup_gold_rupee_item();
    if (mods::hook::add_pre<GoldRupeeGet>(on_gold_rupee_get_pre) != MOD_OK ||
        mods::hook::add_post<GoldRupeeGet>(on_item_get_post) != MOD_OK)
    {
        return MOD_ERROR;
    }
    // The look is a nice-to-have: without it the Gold Rupee still works, it just looks silver.
    if (mods::hook::add_post<TevColorReg>(on_tev_color_post) != MOD_OK ||
        mods::hook::add_post<TevKonstReg>(on_tev_konst_post) != MOD_OK)
    {
        svc_log->warn(mod_ctx, "the Gold Rupee could not be tinted gold");
    }
    if (mods::hook::add_post<MeterItemType>(on_item_type_post) != MOD_OK ||
        mods::hook::add_post<MeterIconColor>(on_icon_color_post) != MOD_OK)
    {
        svc_log->warn(mod_ctx, "the Gold Rupee's message icon could not be set");
    }
    if (mods::hook::add_pre<GetItemFace>(on_get_item_face_pre) != MOD_OK ||
        mods::hook::add_pre<GetItemJingle>(on_get_item_jingle_pre) != MOD_OK)
    {
        svc_log->warn(mod_ctx, "the Gold Rupee's face and jingle could not be set");
    }
    if (mods::hook::add_pre<DemoItemAction>(on_demo_item_action_pre) != MOD_OK ||
        mods::hook::add_post<DemoItemAction>(on_demo_item_action_post) != MOD_OK)
    {
        svc_log->warn(mod_ctx, "the Gold Rupee's sparkle could not be added");
    }
    g_goldTextHooked = mods::hook::add_pre<MessageColor>(on_message_color_pre) == MOD_OK &&
                       mods::hook::add_post<MessageColor>(on_message_color_post) == MOD_OK;
    if (!g_goldTextHooked) {
        svc_log->warn(mod_ctx, "the Gold Rupee's text color could not be set; it uses yellow");
    }
    // The slot's message is blank in every language, so the English text stands in for the
    // European languages too.
    constexpr MessageLanguage kLanguages[] = {MESSAGE_LANGUAGE_ENGLISH, MESSAGE_LANGUAGE_GERMAN,
        MESSAGE_LANGUAGE_FRENCH, MESSAGE_LANGUAGE_SPANISH, MESSAGE_LANGUAGE_ITALIAN};
    for (MessageLanguage language : kLanguages) {
        MessageOverrideHandle handle = 0;
        if (svc_message->override_message_fn(mod_ctx, 0, kGoldRupeeMessage, language,
                on_gold_rupee_text, nullptr, &handle) != MOD_OK)
        {
            svc_log->warn(mod_ctx, "the Gold Rupee's message could not be set");
        }
    }
    return MOD_OK;
}

// ---------------------------------------------------------------------------------------------
// Malo Mart letter
// ---------------------------------------------------------------------------------------------

constexpr int kLetterSlot = 63;           // vanilla uses slots 0-15
constexpr int kArmorLetterSlot = 62;
constexpr u16 kTempleOfTimeClearFlag = 267;  // dSv_event_flag_c::F_0267 - Temple of Time clear
constexpr u16 kCitySkyClearFlag = 268;    // dSv_event_flag_c::F_0268 - City in the Sky clear
constexpr u16 kMaloMartOpenFlag = 281;    // dSv_event_flag_c::F_0281 - Malo Mart opens in Castle Town
constexpr const char* kLetterSenderText = "Malo Mart";
RegisteredText g_letterSubject;
RegisteredText g_letterSender;
RegisteredText g_letterBody;
RegisteredText g_armorLetterSubject;
RegisteredText g_armorLetterBody;
bool g_lettersReady = false;
bool g_armorLetterReady = false;

ModResult build_letter_messages() {
    std::vector<uint8_t> subject;
    append_text(subject, "Blue Potion");
    std::vector<uint8_t> sender;
    append_text(sender, kLetterSenderText);
    std::vector<uint8_t> body;
    append_text(body,
        // A letter page holds 12 lines of about 33 characters. The signature is centered and red,
        // like Barnes's letters.
        "Heroes, we are expanding our\n"
        "inventory at the Malo Mart!\n"
        "\n"
        "Come see a new and more potent\n"
        "formulation of a healing potion\n"
        "for yourself!\n"
        "\n"
        "Don't miss its heavenly effect,\n"
        "never before seen in this land!\n"
        "See you soon!\n"
        "               ");  // centered under the text, as Barnes signs
    append_color(body, MESSAGE_COLOR_RED);
    append_text(body, "Malo Mart");
    append_color(body, MESSAGE_COLOR_DEFAULT);

    // Letter strings live in the common message group (0).
    const MessageEntryData entry = message_entry(MESSAGE_DRAW_INSTANT);
    ModResult result = register_text(0, subject, entry, g_letterSubject);
    if (result == MOD_OK) {
        result = register_text(0, sender, entry, g_letterSender);
    }
    if (result == MOD_OK) {
        result = register_text(0, body, entry, g_letterBody);
    }
    g_lettersReady = result == MOD_OK;
    if (!g_lettersReady) {
        return result;
    }

    std::vector<uint8_t> armorSubject;
    append_text(armorSubject, "Magic Armor");
    std::vector<uint8_t> armorBody;
    append_text(armorBody,
        "Heroes, a legendary treasure\n"
        "has arrived at the Malo Mart!\n"
        "\n"
        "The Magic Armor is restored and\n"
        "ready to shield you with the\n"
        "power of your Rupees!\n"
        "\n"
        "Only the bravest wallets\n"
        "need apply!\n"
        "See you soon!\n"
        "               ");
    append_color(armorBody, MESSAGE_COLOR_RED);
    append_text(armorBody, "Malo Mart");
    append_color(armorBody, MESSAGE_COLOR_DEFAULT);
    ModResult armor = register_text(0, armorSubject, entry, g_armorLetterSubject);
    if (armor == MOD_OK) {
        armor = register_text(0, armorBody, entry, g_armorLetterBody);
    }
    g_armorLetterReady = armor == MOD_OK;
    return armor;
}

// The postman delivers any letter whose event flag is set and that hasn't been received yet, so
// filling an empty slot keyed to the City in the Sky flag is all it takes.
// Letter screens such as Twilit Essentials' Collection only list the 16 vanilla slots, so the
// Blue Potion and Magic Armor news now come in Malo Mart's own letter (slot 8), re-sent by the
// postman (see update_malo_letter). The extra slots stay empty.
void apply_letter(bool) {
    dMenu_Letter::letter_data[kLetterSlot] = dMenu_LetterData{0, 0, 0, 0};
}

// Vanilla Malo Mart opening letter (letter slot 8, sent when the Castle Town branch opens). It
// advertises the Magic Armor as a grand opening special, so with the armor delayed it says the
// armor is coming soon instead. English text only.
constexpr u32 kMaloOpeningLetterBody = 0x0A95;

bool replace_once(std::vector<uint8_t>& text, const char* from, const char* to) {
    const size_t length = std::strlen(from);
    auto it = std::search(text.begin(), text.end(), from, from + length);
    if (it == text.end()) {
        return false;
    }
    const size_t at = static_cast<size_t>(it - text.begin());
    text.erase(text.begin() + at, text.begin() + at + length);
    text.insert(text.begin() + at, to, to + std::strlen(to));
    return true;
}

// Which news Malo Mart's letter (slot 8) carries: the grand opening, then the Magic Armor once
// the Temple of Time is cleared (Magic Armor Delay), then the Blue Potion once City in the Sky is
// cleared (Blue Potion Delay).
enum MaloLetter { MALO_OPENING, MALO_ARMOR, MALO_BLUE };
bool armor_uses_rupees();
constexpr int kMaloLetterSlot = 8;
constexpr u32 kMaloOpeningLetterSubject = 0x09CD;

MaloLetter malo_letter_version() {
    if (revamp_enabled() &&
        dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[kCitySkyClearFlag]))
    {
        return MALO_BLUE;
    }
    if (armor_delay_enabled() &&
        dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[kTempleOfTimeClearFlag]))
    {
        return MALO_ARMOR;
    }
    return MALO_OPENING;
}

void finish_letter_text(std::vector<uint8_t>& out, MessageTextData* outText) {
    out.push_back(0);
    outText->text = out.data();
    outText->text_size = out.size();
}

void append_malo_signature(std::vector<uint8_t>& out) {
    append_text(out, "See you soon!\n               ");  // centered, as Barnes signs
    append_color(out, MESSAGE_COLOR_RED);
    append_text(out, "Malo Mart");
    append_color(out, MESSAGE_COLOR_DEFAULT);
}

bool on_malo_letter_subject(
    ModContext*, const MessageOverrideContext* message, MessageTextData* outText, void*) {
    if (message == nullptr || outText == nullptr) {
        return false;
    }
    const MaloLetter version = malo_letter_version();
    if (version == MALO_OPENING) {
        return false;
    }
    static std::vector<uint8_t> out;
    out.clear();
    append_text(out, version == MALO_BLUE ? "A new healing potion!" : "A legendary treasure!");
    finish_letter_text(out, outText);
    return true;
}

bool on_malo_opening_letter(
    ModContext*, const MessageOverrideContext* message, MessageTextData* outText, void*) {
    if (message == nullptr || outText == nullptr || message->original_text == nullptr) {
        return false;
    }
    static std::vector<uint8_t> out;
    out.clear();
    const MaloLetter version = malo_letter_version();
    if (version == MALO_BLUE) {
        append_text(out,
            "Heroes, we are expanding our\n"
            "inventory at the Malo Mart!\n"
            "\n"
            "Come see a new and more potent\n"
            "formulation of a healing potion\n"
            "for yourself!\n"
            "\n"
            "Don't miss its heavenly effect,\n"
            "never before seen in this land!\n");
        append_malo_signature(out);
        finish_letter_text(out, outText);
        return true;
    }
    if (version == MALO_ARMOR) {
        append_text(out,
            "Heroes, a legendary treasure\n"
            "has arrived at the Malo Mart!\n"
            "\n"
            "The Magic Armor is restored and\n");
        append_text(out, armor_uses_rupees() ? "ready to shield you with the\n"
                                                  "power of your Rupees!\n"
                                                : "ready to shield you from\n"
                                                  "harm!\n");
        append_text(out,
            "\n"
            "Only the bravest wallets\n"
            "need apply!\n");
        append_malo_signature(out);
        finish_letter_text(out, outText);
        return true;
    }
    if (!armor_delay_enabled()) {
        return false;
    }
    // The Castle Town branch can open before the Temple of Time, while the armor is still being
    // repaired, so the letter leaves the armor out: everything from the red "!GRAND OPENING
    // SPECIAL!" (and its color tag) to the end becomes a plain sign-off.
    const uint8_t* text = message->original_text;
    size_t size = message->original_text_size;
    while (size > 0 && text[size - 1] == 0) {
        --size;
    }
    static const char kSpecial[] = "!GRAND OPENING SPECIAL!";
    const uint8_t* at = std::search(text, text + size, kSpecial, kSpecial + sizeof(kSpecial) - 1);
    if (at == text + size) {
        svc_log->warn(mod_ctx, "Malo Mart opening letter: unexpected text, left as is");
        return false;
    }
    if (at - text >= 6 && at[-6] == 0x1A && at[-5] == 6) {
        at -= 6;  // the color tag that turns the line red
    }
    out.assign(text, at);
    append_text(out, "Come see us soon, heroes!");
    finish_letter_text(out, outText);
    return true;
}

void register_malo_opening_letter() {
    MessageOverrideHandle handle = 0;
    if (svc_message->override_message_fn(mod_ctx, 0, kMaloOpeningLetterBody,
            MESSAGE_LANGUAGE_ENGLISH, on_malo_opening_letter, nullptr, &handle) != MOD_OK ||
        svc_message->override_message_fn(mod_ctx, 0, kMaloOpeningLetterSubject,
            MESSAGE_LANGUAGE_ENGLISH, on_malo_letter_subject, nullptr, &handle) != MOD_OK)
    {
        svc_log->warn(mod_ctx, "could not update the Malo Mart opening letter");
    }
}

void apply_armor_letter(bool) {
    dMenu_Letter::letter_data[kArmorLetterSlot] = dMenu_LetterData{0, 0, 0, 0};
}

// Once the letter's news changes (Magic Armor, then Blue Potion), a letter already received is
// taken back so the postman brings it again, unread and at the top of the list. Unused read flags
// 62 and 63 remember, in the save, that the armor and potion news were sent.
constexpr int kArmorNewsMark = 62;
constexpr int kBlueNewsMark = 63;

void resend_malo_letter(const char* what) {
    dSv_letter_info_c& info = g_dComIfG_gameInfo.info.getPlayer().getLetterInfo();
    if (!dComIfGs_isLetterGetFlag(kMaloLetterSlot)) {
        char line[128];
        std::snprintf(line, sizeof(line),
            "Malo Mart letter: now carries the %s news; the postman brings it once Malo Mart is "
            "open in Castle Town", what);
        svc_log->info(mod_ctx, line);
        return;
    }
    const u32 bit = 1u << kMaloLetterSlot;
    info.mLetterGetFlags[0] = u32(info.mLetterGetFlags[0]) & ~bit;
    info.mLetterReadFlags[0] = u32(info.mLetterReadFlags[0]) & ~bit;
    int at = 0;
    while (at < 64 && info.mGetNumber[at] != kMaloLetterSlot + 1) {
        ++at;
    }
    for (int i = at; i < 63; ++i) {
        info.mGetNumber[i] = info.mGetNumber[i + 1];
    }
    if (at < 64) {
        info.mGetNumber[63] = 0;
    }
    char line[128];
    std::snprintf(line, sizeof(line),
        "Malo Mart letter: re-sent with the %s news; the postman brings it outdoors", what);
    svc_log->info(mod_ctx, line);
}

void update_malo_letter() {
    const MaloLetter version = malo_letter_version();
    if (version == MALO_BLUE && !dComIfGs_isLetterReadFlag(kBlueNewsMark)) {
        dComIfGs_onLetterReadFlag(kBlueNewsMark);
        dComIfGs_onLetterReadFlag(kArmorNewsMark);
        resend_malo_letter("Blue Potion");
    } else if (version == MALO_ARMOR && !dComIfGs_isLetterReadFlag(kArmorNewsMark)) {
        dComIfGs_onLetterReadFlag(kArmorNewsMark);
        resend_malo_letter("Magic Armor");
    }
    static int last = -1;
    const int state = dComIfGs_isLetterGetFlag(kMaloLetterSlot) ? 1 : 0;
    const int key = version * 2 + state;
    if (key != last) {
        static const char* kNames[] = {"grand opening", "Magic Armor", "Blue Potion"};
        char line[128];
        std::snprintf(line, sizeof(line), "Malo Mart letter (%s): %s", kNames[version],
            state ? "received" : "not received yet");
        svc_log->info(mod_ctx, line);
        last = key;
    }
}

bool is_letter_message(u32 id) {
    return (g_lettersReady &&
               (id == g_letterSubject.id || id == g_letterSender.id || id == g_letterBody.id)) ||
           (g_armorLetterReady && (id == g_armorLetterSubject.id || id == g_armorLetterBody.id));
}

// The letter menu draws strings with its own text reader, which looks up every ID above 5000 in
// the current area's message file. Our letter strings live in the common file, so while one of
// them is being drawn, point the "area" file at the common file. The reader reloads the real
// area file on its next lookup because the pointer changes back afterwards.
void* g_savedStageMsg = nullptr;
bool g_stageMsgSwapped = false;

HookAction on_msg_string_pre(ModContext*, void* args, void*, void*) {
    const u32 id = mods::arg<u32>(args, 1);
    void* common = dMeter2Info_getMsgResource();
    if (!is_letter_message(id) || common == nullptr || g_stageMsgSwapped) {
        return HOOK_CONTINUE;
    }
    g_savedStageMsg = dMeter2Info_getStageMsgResource();
    g_stageMsgSwapped = true;
    dMeter2Info_setStageMsgResource(common);
    return HOOK_CONTINUE;
}

void on_msg_string_post(ModContext*, void*, void*, void*) {
    if (g_stageMsgSwapped) {
        dMeter2Info_setStageMsgResource(g_savedStageMsg);
        g_stageMsgSwapped = false;
        g_savedStageMsg = nullptr;
    }
}

// const char* dMsgObject_c::getLetterName(): the postman's "letter from <name>" reads the sender
// straight out of the common message file, where a mod-added ID can't be found.
void on_letter_name_post(ModContext*, void* args, void* retval, void*) {
    auto* object = mods::arg<dMsgObject_c*>(args, 0);
    if (object == nullptr || retval == nullptr || !g_lettersReady ||
        object->getLetterNameIDLocal() != g_letterSender.id)
    {
        return;
    }
    *static_cast<const char**>(retval) = kLetterSenderText;
}

// ---------------------------------------------------------------------------------------------
// Shop item tags
// ---------------------------------------------------------------------------------------------

constexpr size_t kMaxTrackedTags = 16;
fpc_ProcID g_hiddenTags[kMaxTrackedTags];
fpc_ProcID g_signTags[kMaxTrackedTags];
fpc_ProcID g_ammoTags[kMaxTrackedTags];

// The vanilla flow and item of each arrow or bomb tag, by the same slot as g_ammoTags.
struct AmmoTagInfo {
    s16 nativeFlow = 0;
    uint8_t itemNo = 0;
};
AmmoTagInfo g_ammoTagInfo[kMaxTrackedTags];

// Where each sign tag stands and which vanilla flow it had, by the same slot as g_signTags.
struct SignInfo {
    cXyz pos;
    s16 nativeFlow = 0;
    SignKind kind = SIGN_BLUE_POTION;
};
SignInfo g_signInfo[kMaxTrackedTags];

bool contains(const fpc_ProcID (&list)[kMaxTrackedTags], fpc_ProcID id) {
    return std::find(std::begin(list), std::end(list), id) != std::end(list);
}

size_t remember(fpc_ProcID (&list)[kMaxTrackedTags], fpc_ProcID id) {
    for (size_t i = 0; i < kMaxTrackedTags; ++i) {
        if (list[i] == id) {
            return i;
        }
    }
    for (size_t i = 0; i < kMaxTrackedTags; ++i) {
        if (list[i] == fpcM_ERROR_PROCESS_ID_e) {
            list[i] = id;
            return i;
        }
    }
    list[0] = id;  // full: overwrite the oldest-looking entry
    return 0;
}

int index_of(const fpc_ProcID (&list)[kMaxTrackedTags], fpc_ProcID id) {
    for (size_t i = 0; i < kMaxTrackedTags; ++i) {
        if (list[i] == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void forget_all() {
    std::fill(std::begin(g_hiddenTags), std::end(g_hiddenTags), fpcM_ERROR_PROCESS_ID_e);
    std::fill(std::begin(g_signTags), std::end(g_signTags), fpcM_ERROR_PROCESS_ID_e);
    std::fill(std::begin(g_ammoTags), std::end(g_ammoTags), fpcM_ERROR_PROCESS_ID_e);
}

bool stage_is(const char* name) {
    const char* stage = dComIfGp_getStartStageName();
    return stage != nullptr && std::strcmp(stage, name) == 0;
}

// int daTag_ShopItem_c::create(): decide what happens to each arrow, bomb and Blue Potion slot.
void on_tag_create_post(ModContext*, void* args, void* retval, void*) {
    auto* tag = mods::arg<daTag_ShopItem_c*>(args, 0);
    if (tag == nullptr || retval == nullptr || *static_cast<int*>(retval) != cPhs_COMPLEATE_e) {
        return;
    }
    const u32 param = fopAcM_GetParam(tag);
    if ((param & 0xFF) == dItemNo_NONE_e && stage_is("R_SP160")) {
        g_armorSoldFlow = static_cast<uint16_t>(tag->home.angle.x);  // Magic Armor sold out
    }
    AmmoItem ammo{};
    if (fill_up_enabled() && ammo_item(static_cast<uint8_t>(param & 0xFF), ammo) &&
        ammo.kind == AMMO_ARROWS)
    {
        const size_t slot = remember(g_ammoTags, fopAcM_GetID(tag));
        g_ammoTagInfo[slot].nativeFlow = tag->home.angle.x;
        g_ammoTagInfo[slot].itemNo = static_cast<uint8_t>(param & 0xFF);
        return;
    }
    if ((param & 0xFF) == dItemNo_ARMOR_e) {
        if (armor_delay_enabled() && stage_is("R_SP160") &&
            dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[kMaloMartOpenFlag]) &&
            !dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[kTempleOfTimeClearFlag]))
        {
            // Castle Town Malo Mart before the Temple of Time: item 0xFF makes the shop show the
            // empty armor stand it uses once the armor is sold, and mark the slot as sold out.
            // Chudley's shop (before Malo Mart opens) is left alone.
            fopAcM_SetParam(tag, (param & ~0xFFu) | 0xFF);
            const size_t slot = remember(g_signTags, fopAcM_GetID(tag));
            g_signInfo[slot].pos = tag->current.pos;
            g_signInfo[slot].nativeFlow = tag->home.angle.x;
            g_signInfo[slot].kind = SIGN_MAGIC_ARMOR;
            char message[96];
            std::snprintf(message, sizeof(message), "Magic Armor stand delayed (flow %d)",
                int(tag->home.angle.x));
            svc_log->info(mod_ctx, message);
        } else if (stage_is("R_SP160")) {
            const char* why =
                !armor_delay_enabled() ? "Magic Armor Delay is off"
                : !dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[kMaloMartOpenFlag])
                    ? "Malo Mart isn't open in Castle Town yet"
                    : "the Temple of Time is cleared";
            char message[96];
            std::snprintf(message, sizeof(message), "Magic Armor on sale: %s", why);
            svc_log->info(mod_ctx, message);
        }
        return;
    }
    if (!revamp_enabled() || (param & 0xFF) != dItemNo_BLUE_BOTTLE_e) {
        return;
    }

    if (stage_is("F_SP109")) {
        // Goron kid in Kakariko: never spawn the potion. With no item actor the shop treats the
        // slot as empty and the cursor skips it.
        remember(g_hiddenTags, fopAcM_GetID(tag));
    } else if (stage_is("R_SP160") &&
               dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[kMaloMartOpenFlag]) &&
               !dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[kCitySkyClearFlag]))
    {
        // Castle Town Malo Mart before City in the Sky: item 0xFF makes the shop spawn a
        // sold-out sign and mark the slot as sold out. Chudley's shop (before Malo Mart opens)
        // is left alone, so the Blue Potion is on sale there at its full price as in vanilla.
        fopAcM_SetParam(tag, (param & ~0xFFu) | 0xFF);
        const size_t slot = remember(g_signTags, fopAcM_GetID(tag));
        g_signInfo[slot].pos = tag->current.pos;
        g_signInfo[slot].nativeFlow = tag->home.angle.x;
        g_signInfo[slot].kind = SIGN_BLUE_POTION;
    }
}

// int daTag_ShopItem_c::Execute()
HookAction on_tag_execute_pre(ModContext*, void* args, void* retval, void*) {
    auto* tag = mods::arg<daTag_ShopItem_c*>(args, 0);
    if (tag == nullptr) {
        return HOOK_CONTINUE;
    }
    const fpc_ProcID id = fopAcM_GetID(tag);
    if (contains(g_hiddenTags, id)) {
        if (retval != nullptr) {
            *static_cast<int*>(retval) = 1;
        }
        return HOOK_SKIP_ORIGINAL;
    }
    const int ammo = index_of(g_ammoTags, id);
    if (ammo >= 0) {
        // Make sure the item's purchase flow leads into our talk (built once the area's
        // message data is loaded).
        const AmmoTagInfo& info = g_ammoTagInfo[ammo];
        offer_for(dMsgObject_getGroupID(), static_cast<uint16_t>(info.nativeFlow), info.itemNo);
    }
    const int sign = index_of(g_signTags, id);
    if (sign >= 0) {
        // Point the slot's flows at our sold-out message for the active message group.
        const SignFlow* flow =
            sign_flow_for(dMsgObject_getGroupID(), g_signInfo[sign].kind,
                static_cast<uint16_t>(g_signInfo[sign].nativeFlow));
        if (flow != nullptr) {
            tag->home.angle.x = static_cast<s16>(flow->firstNode);
        }
    }
    return HOOK_CONTINUE;
}

// bool dShopSystem_c::searchItemActor(): the shopkeeper copies each slot's flow when the shop is
// set up, which can be before our sign text is ready. Once set up (true, polled every frame),
// point each sign slot's copied flow at our text.
void on_shop_search_items_post(ModContext*, void* args, void* retval, void*) {
    auto* shop = mods::arg<dShopSystem_c*>(args, 0);
    if (shop == nullptr || retval == nullptr || !*static_cast<bool*>(retval)) {
        return;
    }
    dShopItemCtrl_c* items = shop->getShopItemCtrlP();
    for (int i = 0; i < 7; ++i) {
        const int sign = index_of(g_signTags, static_cast<fpc_ProcID>(items->getItemIndex(i)));
        if (sign < 0) {
            continue;
        }
        const SignFlow* flow = sign_flow_for(dMsgObject_getGroupID(), g_signInfo[sign].kind,
            static_cast<uint16_t>(g_signInfo[sign].nativeFlow));
        if (flow != nullptr && items->getMessageIndex(i) != flow->firstNode) {
            char message[128];
            std::snprintf(message, sizeof(message),
                "sign slot %d: shop flow %d -> %d (group %d)", i,
                int(items->getMessageIndex(i)), int(flow->firstNode),
                int(dMsgObject_getGroupID()));
            svc_log->info(mod_ctx, message);
            items->setMessageIndex(i, flow->firstNode);
        }
    }
}

// const char* daShopItem_c::getShopArcname(): an empty slot in this shop normally gets the big
// Magic Armor sold-out stand. Our sign gets the small sold-out crate used by other shops instead.
void on_shop_item_arcname_post(ModContext*, void* args, void* retval, void*) {
    auto* item = mods::arg<daShopItem_c*>(args, 0);
    if (item == nullptr || retval == nullptr || item->m_itemNo != dItemNo_NONE_e ||
        item->mShopItemID != daShopItem_c::SHOP_ITEMNO_ARMOR_SOLD)
    {
        return;
    }
    for (size_t i = 0; i < kMaxTrackedTags; ++i) {
        if (g_signTags[i] != fpcM_ERROR_PROCESS_ID_e && g_signInfo[i].kind == SIGN_BLUE_POTION &&
            g_signInfo[i].pos.abs2(item->current.pos) < 1.0f)
        {
            item->mShopItemID = daShopItem_c::SHOP_ITEMNO_SOLD;
            *static_cast<const char**>(retval) =
                daShopItem_c::mData[daShopItem_c::SHOP_ITEMNO_SOLD].get_arcName();
            return;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Treasure chests
// ---------------------------------------------------------------------------------------------

// Rupees found in chests can be one size smaller or bigger along 1 / 5 / 10 / 20 / 50 / 100 /
// 200 / 500. A green Rupee can't get smaller, so a chest is never empty. Anything that isn't a
// Rupee is left alone.
enum ChestRupeeSize : int64_t { CHEST_SMALLER, CHEST_SAME, CHEST_BIGGER, CHEST_SIZE_COUNT };
constexpr const char* kChestSizeLabels[CHEST_SIZE_COUNT] = {"Smaller", "Same (vanilla)", "Bigger"};
ConfigVarHandle g_cvarChestRupees = 0;  // the pre-2.6.0 on/off switch, only read to migrate
ConfigVarHandle g_cvarChestSize = 0;

bool on_chest_reward(const ItemCheckInfo* info, ItemCheckResolution* outResult) {
    if (std::strncmp(info->name, ITEM_CHECK_CHEST_PREFIX, std::strlen(ITEM_CHECK_CHEST_PREFIX)) !=
            0 ||
        config_int(g_cvarChestSize, CHEST_SAME) == CHEST_SAME)
    {
        return false;
    }
    static constexpr uint8_t kLadder[] = {dItemNo_GREEN_RUPEE_e, dItemNo_BLUE_RUPEE_e,
        dItemNo_YELLOW_RUPEE_e, dItemNo_RED_RUPEE_e, dItemNo_PURPLE_RUPEE_e,
        dItemNo_ORANGE_RUPEE_e, dItemNo_SILVER_RUPEE_e, kGoldRupee};
    constexpr int kLadderSize = int(sizeof(kLadder));
    int step = -1;
    for (int i = 0; i < kLadderSize; ++i) {
        if (kLadder[i] == info->current_item) {
            step = i;
            break;
        }
    }
    if (step < 0) {
        return false;
    }
    const bool bigger = config_int(g_cvarChestSize, CHEST_SAME) == CHEST_BIGGER;
    step = std::clamp(step + (bigger ? 1 : -1), 0, kLadderSize - 1);
    const uint8_t item = kLadder[step];
    if (item == info->current_item) {
        return false;
    }
    outResult->item = item;
    outResult->display_item = dItemNo_NONE_e;
    outResult->was_resolved = true;
    return true;
}

// Optional: Jovani's cat Gengle gives Gold Rupees instead of silver ones once Jovani is freed.
ConfigVarHandle g_cvarJovaniGold = 0;

bool on_jovani_reward(const ItemCheckInfo* info, ItemCheckResolution* outResult) {
    if (std::strcmp(info->name, ITEM_CHECK_JOVANI_REWARD_2) != 0 ||
        info->current_item != dItemNo_SILVER_RUPEE_e || !config_bool(g_cvarJovaniGold, false))
    {
        return false;
    }
    outResult->item = kGoldRupee;
    outResult->display_item = dItemNo_NONE_e;
    outResult->was_resolved = true;
    return true;
}

// One resolver for every check this mod changes: chests, Jovani, then Agitha's bugs.
bool on_check_reward(
    ModContext* ctx, const ItemCheckInfo* info, ItemCheckResolution* outResult, void* userData) {
    if (info == nullptr || outResult == nullptr || info->name == nullptr) {
        return false;
    }
    return on_chest_reward(info, outResult) || on_jovani_reward(info, outResult) ||
           on_bug_reward(ctx, info, outResult, userData);
}

// ---------------------------------------------------------------------------------------------
// Rupee drops
// ---------------------------------------------------------------------------------------------

// Grass, pots, rocks and enemies drop from a drop table: 16 slots (Rupees, hearts, ammo or
// nothing), one picked at random by fopAcM_getItemNoFromTableNo. Two optional changes, applied to
// what it picked:
// - Rupee drop rate: 50% makes Rupees half as likely (some become nothing), 200% twice as likely
//   (some empty slots become one of the table's Rupees). Hearts and ammo are never touched, and a
//   table with no Rupees never drops one.
// - Bigger Rupee drops: every dropped Rupee is one size up (green > blue > yellow > red > purple >
//   orange > silver). Silver stays silver.
ConfigVarHandle g_cvarDropRate = 0;   // percent
ConfigVarHandle g_cvarDropBigger = 0;

struct DropTables {
    char name[11];
    u8 count;
    u8 padding[4];
    u8 slots[255][16];
};

bool is_rupee_item(uint8_t item) {
    return item >= dItemNo_GREEN_RUPEE_e && item <= dItemNo_SILVER_RUPEE_e;
}

uint8_t bigger_rupee(uint8_t item) {
    return item < dItemNo_SILVER_RUPEE_e ? item + 1 : item;
}

void on_drop_table_item_post(ModContext*, void* args, void* retval, void*) {
    if (retval == nullptr) {
        return;
    }
    u8& item = *static_cast<u8*>(retval);
    const u8 table = mods::arg<u8>(args, 0);
    const int rate = int(config_int(g_cvarDropRate, 100));
    const auto* tables = static_cast<const DropTables*>(dComIfGp_getItemTable());
    if (rate != 100 && table != 255 && tables != nullptr) {
        const u8* slots = tables->slots[table];
        int rupees = 0;
        int empty = 0;
        for (int i = 0; i < 16; ++i) {
            rupees += is_rupee_item(slots[i]) ? 1 : 0;
            empty += slots[i] == dItemNo_NONE_e ? 1 : 0;
        }
        if (rate < 100 && is_rupee_item(item)) {
            if (cM_rndF(100.0f) >= rate) {
                item = dItemNo_NONE_e;
            }
        } else if (rate > 100 && item == dItemNo_NONE_e && rupees > 0 && empty > 0) {
            // Vanilla chance is rupees/16; aim for rate% of it, filled from the empty slots.
            const float extra = std::min(16.0f, rupees * rate / 100.0f) - rupees;
            if (cM_rndF(float(empty)) < extra) {
                int pick = int(cM_rndF(float(rupees)));
                for (int i = 0; i < 16; ++i) {
                    if (is_rupee_item(slots[i]) && pick-- == 0) {
                        item = slots[i];
                        break;
                    }
                }
            }
        }
    }
    if (is_rupee_item(item) && config_bool(g_cvarDropBigger, false)) {
        item = bigger_rupee(item);
    }
}

// ---------------------------------------------------------------------------------------------
// Magic Armor
// ---------------------------------------------------------------------------------------------

// While worn, the Magic Armor takes 1 Rupee every 11 frames at 30 frames a second, about 3 a
// second (in daAlink_c::execute), and 10 Rupees per quarter heart of damage instead of hearts (in
// daAlink_c::setDamagePoint). Both go through
// dComIfGp_setItemRupeeCount, which is changed only while one of those two is running.
// Optionally, some of the Rupees a hit takes are dropped around Link to be picked back up.
constexpr int kVanillaArmorHitRupees = 10;
ConfigVarHandle g_cvarArmorDrain = 0;    // drain speed, percent of vanilla
ConfigVarHandle g_cvarArmorHit = 0;      // Rupees per quarter heart of damage
ConfigVarHandle g_cvarArmorDrop = 0;     // percent of a hit's Rupees dropped
daAlink_c* g_armorHitLink = nullptr;     // set while a Magic Armor hit is being applied
int g_armorHitLost = 0;                  // Rupees that hit actually took
int g_armorHitPoints = 0;                // quarter hearts the hit would have taken
ConfigVarHandle g_cvarArmorDefense = 0;  // percent of each hit the armor blocks (100 = vanilla)
ConfigVarHandle g_cvarArmorLight = 0;    // the armor never turns heavy at 0 Rupees

bool armor_light_enabled() {
    return config_bool(g_cvarArmorLight, false);
}

// BOOL daAlink_c::checkMagicArmorHeavy() const: true while the armor is worn with 0 Rupees, which
// slows Link down, sinks him and so on. With the option on it's never heavy, except where the
// game asks whether the armor still protects (checkMagicArmorNoDamage), so it still goes dormant
// and stops blocking hits at 0 Rupees.
int g_armorNoDamageDepth = 0;

HookAction on_armor_no_damage_pre(ModContext*, void*, void*, void*) {
    ++g_armorNoDamageDepth;
    return HOOK_CONTINUE;
}

void on_armor_no_damage_post(ModContext*, void*, void*, void*) {
    g_armorNoDamageDepth = std::max(0, g_armorNoDamageDepth - 1);
}

bool armor_uses_rupees();

// When the armor costs nothing (no Rupees per hit and no drain), an empty wallet doesn't matter:
// it's never heavy and never goes dormant, so it keeps protecting at 0 Rupees.
void on_armor_heavy_post(ModContext*, void*, void* retval, void*) {
    if (retval != nullptr &&
        ((g_armorNoDamageDepth == 0 && armor_light_enabled()) || !armor_uses_rupees())) {
        *static_cast<BOOL*>(retval) = FALSE;
    }
}
bool g_armorDraining = false;            // set while Link's execute runs with the armor working
int g_armorDrainRemainder = 0;

HookAction on_link_damage_pre(ModContext*, void* args, void*, void*) {
    auto* link = mods::arg<daAlink_c*>(args, 0);
    g_armorHitLink = link != nullptr && link->checkMagicArmorNoDamage() ? link : nullptr;
    g_armorHitLost = 0;
    g_armorHitPoints = 0;
    return HOOK_CONTINUE;
}

// Drops `amount` Rupees around Link in a few big coins: orange, purple, red, blue and green.
void drop_rupees(daAlink_c* link, int amount) {
    struct Coin {
        int value;
        uint8_t item;
    };
    constexpr Coin kCoins[] = {{100, dItemNo_ORANGE_RUPEE_e}, {50, dItemNo_PURPLE_RUPEE_e},
        {20, dItemNo_RED_RUPEE_e}, {5, dItemNo_BLUE_RUPEE_e}, {1, dItemNo_GREEN_RUPEE_e}};
    constexpr int kMaxCoins = 8;
    int coins = 0;
    for (const Coin& coin : kCoins) {
        while (amount >= coin.value && coins < kMaxCoins) {
            cXyz pos = link->current.pos;
            pos.y += 60.0f;
            csXyz angle(0, static_cast<s16>(cM_rndF(65535.0f)), 0);
            cXyz scale(1.0f, 1.0f, 1.0f);
            f32 speedF = 6.0f + cM_rndF(6.0f);
            f32 speedY = 18.0f + cM_rndF(8.0f);
            fopAcM_fastCreateItem(&pos, coin.item, fopAcM_GetRoomNo(link), &angle, &scale,
                &speedF, &speedY, -1, 0, nullptr);
            amount -= coin.value;
            ++coins;
        }
    }
}

void on_link_damage_post(ModContext*, void*, void*, void*) {
    daAlink_c* link = g_armorHitLink;
    g_armorHitLink = nullptr;
    const int drop = g_armorHitLost * int(config_int(g_cvarArmorDrop, 0)) / 100;
    if (link != nullptr && drop > 0) {
        drop_rupees(link, drop);
    }
    // Optional: the armor only blocks part of the hit. The full Rupee toll is still paid, and the
    // unblocked part comes off the hearts (at least a quarter heart).
    const int percent =
        100 - int(std::clamp<int64_t>(config_int(g_cvarArmorDefense, 100), 0, 100));
    if (link != nullptr && percent > 0 && g_armorHitPoints > 0) {
        const int hearts = std::max(1, (g_armorHitPoints * percent + 50) / 100);
        dComIfGp_setItemLifeCount(static_cast<f32>(-hearts), 0);
    }
    g_armorHitPoints = 0;
}

// Link's execute dims the armor (setMagicArmorBrk(0), the dormant blue) when the wallet is empty,
// and lights it again once it isn't. A free armor stays lit: while the wallet is empty, the "lit"
// flag reads as dark during his execute, so neither switch fires, and it's lit once if it was dark.
daAlink_c* g_freeArmorLink = nullptr;
bool g_freeArmorWasDark = false;

HookAction on_link_execute_pre(ModContext*, void* args, void*, void*) {
    auto* link = mods::arg<daAlink_c*>(args, 0);
    g_armorDraining = link != nullptr && link->checkMagicArmorNoDamage();
    g_freeArmorLink = nullptr;
    if (link != nullptr && !armor_uses_rupees() && dComIfGs_getRupee() == 0 &&
        link->checkMagicArmorWearAbility()) {
        g_freeArmorLink = link;
        g_freeArmorWasDark = link->field_0x2fd7 == 0;
        link->field_0x2fd7 = 0;
    }
    return HOOK_CONTINUE;
}

void update_malo_letter();

void on_link_execute_post(ModContext*, void*, void*, void*) {
    g_armorDraining = false;
    if (daAlink_c* link = g_freeArmorLink) {
        g_freeArmorLink = nullptr;
        if (g_freeArmorWasDark) {
            link->setMagicArmorBrk(1);  // also sets the flag back to lit
        } else {
            link->field_0x2fd7 = 1;
        }
    }
    update_malo_letter();
}

// Hena's fishing hole (F_SP127) and her cabin (R_SP127): her code charges 20 (fishing), 100 (canoe) and 5 (Rollgoal)
// directly and pays Rollgoal prizes the same way; the rod pays 10-50 for fishing up junk.
// Anything picked up or bought through a dialogue is left alone.
bool at_fishing_hole() {
    return g_itemGetDepth == 0 && g_flowRupeeDepth == 0 &&
           (stage_is("F_SP127") || stage_is("R_SP127"));  // the pond and Hena's cabin
}

int64_t scale_payout(int64_t amount) {
    const int64_t percent = std::clamp<int64_t>(config_int(g_cvarMinigamePay, 100), 0, 500);
    return (amount * percent + 50) / 100;
}

// ---------------------------------------------------------------------------------------------
// Magic Armor descriptions follow its settings
// ---------------------------------------------------------------------------------------------
//
// The item-get message (common 149), the collection description (common 661) and Malo Mart's
// shelf text (group 4, 5413) say hits cost Rupees instead of health. With lower defense or no Rupee
// toll they say what the armor really does. Vanilla settings keep the vanilla text.
constexpr uint16_t kArmorGetMessage = 149;
constexpr uint16_t kArmorCollectionMessage = 661;
constexpr uint16_t kArmorShopGroup = 4;
constexpr uint16_t kArmorShopMessage = 5413;

struct ArmorTraits {
    int defense;  // percent of each hit blocked
    bool hitCost; // hits cost Rupees
    bool drain;   // Rupees drain while worn
};

ArmorTraits armor_traits() {
    return {int(std::clamp<int64_t>(config_int(g_cvarArmorDefense, 100), 0, 100)),
        config_int(g_cvarArmorHit, kVanillaArmorHitRupees) > 0,
        config_int(g_cvarArmorDrain, 100) > 0};
}

void append_rupees_word(std::vector<uint8_t>& out) {
    append_tag(out, 0xFF, 0, {6});
    append_text(out, "Rupees");
    append_tag(out, 0xFF, 0, {0});
}

// Text with "@" standing for an orange "Rupees".
void append_with_rupees(std::vector<uint8_t>& out, const char* text) {
    for (const char* p = text; *p != 0; ++p) {
        if (*p == '@') {
            append_rupees_word(out);
        } else {
            out.push_back(static_cast<uint8_t>(*p));
        }
    }
}

// Only what applies is said: no word about drain, and no "magical Rupees" when the armor uses no
// Rupees at all (no toll per hit and no drain). "@" stands for an orange "Rupees".
const char* armor_get_body(const ArmorTraits& t) {
    const bool usesRupees = t.hitCost || t.drain;
    if (!usesRupees) {
        if (t.defense >= 100) {
            return "Wear it and the armor will\nprotect you from every hit.\n";
        }
        return t.defense > 0 ? "Wear it and the armor will\nsoften every blow.\n"
                             : "The armor won't protect you\nfrom hits.\n";
    }
    if (t.defense >= 100) {
        return t.hitCost ? "Wear it and your @ will\nbecome magical. The armor will\n"
                           "protect you, so if you get hit,\nyou lose @, not health.\n"
                         : "Wear it and your @ will\nbecome magical. The armor will\n"
                           "protect you from every hit.\n";
    }
    if (t.defense > 0) {
        return t.hitCost ? "Wear it and your @ will\nbecome magical. The armor will\n"
                           "soften blows, so if you get hit,\nyou lose @ and less health.\n"
                         : "Wear it and your @ will\nbecome magical. The armor will\n"
                           "soften every blow.\n";
    }
    return t.hitCost ? "Wear it and your @ will\nbecome magical. The armor won't\n"
                       "protect you, so if you get hit,\nyou lose @ and health.\n"
                     : "Wear it and your @ will\nbecome magical. The armor won't\n"
                       "protect you from hits.\n";
}

bool armor_uses_rupees() {
    const ArmorTraits t = armor_traits();
    return t.hitCost || t.drain;
}

// Test log: one line each time a Magic Armor text is shown with a different result, naming the
// settings it was chosen from, so a play session's log says which wording the player saw.
void log_armor_text(const char* which, bool replaced, const ArmorTraits& t) {
    static char last[3][160];
    const int slot = which[0] == 'i' ? 0 : which[0] == 'm' ? 1 : 2;
    char line[160];
    std::snprintf(line, sizeof(line),
        "Magic Armor %s text: %s (defense %d%%, Rupees per hit %s, drain %s, no heaviness %s)",
        which, replaced ? "mod wording" : "vanilla wording", int(t.defense),
        t.hitCost ? "on" : "off", t.drain ? "on" : "off", armor_light_enabled() ? "on" : "off");
    if (std::strcmp(line, last[slot]) != 0) {
        std::snprintf(last[slot], sizeof(last[slot]), "%s", line);
        svc_log->info(mod_ctx, line);
    }
}

// Full defense keeps the vanilla text while the armor costs Rupees in any way (per hit or by
// draining); the vanilla text never mentions the drain.
bool vanilla_armor_text(const ArmorTraits& t) {
    return t.defense >= 100 && (t.hitCost || t.drain) && !armor_light_enabled();
}

bool on_armor_get_text(
    ModContext*, const MessageOverrideContext* message, MessageTextData* outText, void*) {
    const ArmorTraits t = armor_traits();
    if (message == nullptr || outText == nullptr || message->original_text == nullptr) {
        return false;
    }
    if (vanilla_armor_text(t)) {
        log_armor_text("item-get", false, t);
        return false;
    }
    const uint8_t* text = message->original_text;
    const size_t size = message->original_text_size;
    static const char kWear[] = "Wear it and your ";
    const uint8_t* at = std::search(text, text + size, kWear, kWear + sizeof(kWear) - 1);
    if (at == text + size) {
        svc_log->warn(mod_ctx, "Magic Armor item-get text: unexpected original text, left as is");
        return false;
    }
    log_armor_text("item-get", true, t);
    static std::vector<uint8_t> out;
    out.assign(text, at);
    if (!(t.hitCost || t.drain)) {
        // Free to wear: it works at 0 Rupees too, so the text never brings up Rupees.
        std::string body = armor_get_body(t);
        while (!body.empty() && body.back() == '\n') {
            body.pop_back();
        }
        append_text(out, body.c_str());
        out.push_back(0);
        outText->text = out.data();
        outText->text_size = out.size();
        return true;
    }
    append_with_rupees(out, armor_get_body(t));
    append_with_rupees(out, armor_light_enabled()
                                ? "If you run out of @, the\narmor will go dormant."
                                : "If you run out of @, the\narmor will go dormant and your\n"
                                  "movement will become impaired.");
    out.push_back(0);
    outText->text = out.data();
    outText->text_size = out.size();
    return true;
}

bool on_armor_collection_text(
    ModContext*, const MessageOverrideContext* message, MessageTextData* outText, void*) {
    const ArmorTraits t = armor_traits();
    const bool usesRupees = t.hitCost || t.drain;
    const bool light = armor_light_enabled();
    if (message == nullptr || outText == nullptr) {
        return false;
    }
    if (t.defense > 0 && usesRupees && !light) {
        log_armor_text("menu", false, t);
        return false;  // "protects its wearer by making Rupees magical" still holds
    }
    log_armor_text("menu", true, t);
    const char* text;
    if (!usesRupees) {
        // Free to wear: it never goes dormant or heavy, so no word about Rupees.
        text = t.defense >= 100 ? "Armor that protects its wearer\nfrom every hit."
             : t.defense > 0    ? "Armor that softens every hit."
                                : "Armor with no protective power.";
    } else if (light) {
        // Same first sentence as the text it replaces; only "impedes movement" goes.
        if (t.defense > 0 && usesRupees) {
            text = "Armor that protects its wearer by\nmaking Rupees magical. Without\n"
                   "Rupees, it goes dormant.";
        } else if (t.defense >= 100) {
            text = "Armor that protects its wearer\nfrom every hit. Without Rupees,\n"
                   "it goes dormant.";
        } else if (t.defense > 0) {
            text = "Armor that softens every hit.\nWithout Rupees, it goes dormant.";
        } else {
            text = t.hitCost ? "Armor that takes Rupees for hits\nwithout protecting you."
                             : "Armor with no protective power.";
        }
    } else if (t.defense >= 100) {
        text = "Armor that protects its wearer\nfrom every hit. Without Rupees,\nit impedes movement.";
    } else if (t.defense > 0) {
        text = "Armor that softens every hit.\nWithout Rupees, it impedes\nmovement.";
    } else {
        text = t.hitCost ? "Armor that takes Rupees for hits\nwithout protecting you. Without\n"
                           "Rupees, it impedes movement."
                         : "Armor with no protective power.\nWithout Rupees, it impedes\n"
                           "movement.";
    }
    static std::vector<uint8_t> out;
    out.clear();
    append_text(out, text);
    out.push_back(0);
    outText->text = out.data();
    outText->text_size = out.size();
    return true;
}

// The shelf text says nothing about protection or drain, only that it's for those who value
// their lives over their Rupees; that stays true while the armor costs Rupees in any way.
bool on_armor_shop_text(
    ModContext*, const MessageOverrideContext* message, MessageTextData* outText, void*) {
    const ArmorTraits t = armor_traits();
    if (message == nullptr || outText == nullptr) {
        return false;
    }
    if (t.hitCost || t.drain) {
        log_armor_text("shop shelf", false, t);
        return false;
    }
    log_armor_text("shop shelf", true, t);
    static std::vector<uint8_t> out;
    out.clear();
    append_tag(out, 0xFF, 0, {8});
    append_text(out, "Magic Armor");
    append_tag(out, 0xFF, 0, {0});
    // With no Rupee cost the vanilla warning no longer fits; the shelf praises its looks instead.
    append_text(out, "\nArmor for our most precious\ncustomers. Its crimson and\n"
                     "gold turn every head!");
    out.push_back(0);
    outText->text = out.data();
    outText->text_size = out.size();
    return true;
}

// Malo Mart's price card for the armor (group 4, 5440) ends "What's a few Rupees to stay alive?".
// It shares the price override; when the armor costs no Rupees, it keeps the price line and
// praises the armor's looks instead.
constexpr uint16_t kArmorSpecialMessage = 5440;
constexpr int64_t kArmorVanillaPrice = 598;

bool armor_special_text(const MessageOverrideContext* message, MessageTextData* outText) {
    if (message->group != kArmorShopGroup || message->message_id != kArmorSpecialMessage ||
        message->language != MESSAGE_LANGUAGE_ENGLISH) {
        return false;
    }
    const ArmorTraits t = armor_traits();
    if (t.hitCost || t.drain) {
        log_armor_text("shop price", false, t);
        return false;
    }
    log_armor_text("shop price", true, t);
    static std::vector<uint8_t> out;
    out.clear();
    append_tag(out, 0xFF, 0, {8});
    append_text(out, "Magic Armor");
    append_tag(out, 0xFF, 0, {0});
    append_text(out, " ");
    append_tag(out, 0xFF, 0, {1});
    append_text(out, "!Special! ");
    append_tag(out, 0xFF, 0, {6});
    append_number(out, text_prices_enabled() ? scale(kArmorVanillaPrice) : kArmorVanillaPrice);
    append_text(out, " Rupees");
    append_tag(out, 0xFF, 0, {0});
    append_text(out, "\nArmor for our most precious\ncustomers. Its crimson and\n"
                     "gold turn every head!");
    out.push_back(0);
    outText->text = out.data();
    outText->text_size = out.size();
    return true;
}

void register_armor_text() {
    MessageOverrideHandle handle = 0;
    if (svc_message->override_message_fn(mod_ctx, 0, kArmorGetMessage, MESSAGE_LANGUAGE_ENGLISH,
            on_armor_get_text, nullptr, &handle) != MOD_OK ||
        svc_message->override_message_fn(mod_ctx, 0, kArmorCollectionMessage,
            MESSAGE_LANGUAGE_ENGLISH, on_armor_collection_text, nullptr, &handle) != MOD_OK ||
        svc_message->override_message_fn(mod_ctx, kArmorShopGroup, kArmorShopMessage,
            MESSAGE_LANGUAGE_ENGLISH, on_armor_shop_text, nullptr, &handle) != MOD_OK)
    {
        svc_log->warn(mod_ctx, "some Magic Armor descriptions keep the vanilla text");
    }
}

// Hena's Rollgoal prize follows the multiplier like her fee, so a win still pays more than it
// costs; the payout percentage then applies on top. Vanilla pays twice the fee (10 for 5). With
// real-world inflation (the Average preset) the prize stays vanilla (10, and 1,000 for clearing
// every course) while the fee goes up, but never less than the multiplied fee plus one, so a win
// still pays more than it cost in every region.
int64_t rollgoal_prize(int64_t vanilla) {
    int64_t prize = vanilla;
    if (config_bool(g_cvarScaleHena, true)) {
        prize = scale(vanilla);
        if (inflation_enabled() && vanilla >= 2) {
            prize = std::max(vanilla, scale(vanilla / 2) + 1);
        }
    }
    return std::min<int64_t>(scale_payout(prize), 30000);
}

HookAction on_rupee_count_pre(ModContext*, void* args, void*, void*) {
    s32& amount = mods::arg_ref<s32>(args, 0);
    if (amount > 0) {
        if (g_plummPayout || at_fishing_hole()) {
            const s32 vanilla = amount;
            amount = static_cast<s32>(g_henaDepth > 0
                ? rollgoal_prize(amount)
                : std::min<int64_t>(scale_payout(amount), 30000));
            char message[64];
            std::snprintf(message, sizeof(message), "minigame payout %d -> %d", int(vanilla), int(amount));
            svc_log->info(mod_ctx, message);
        }
        return HOOK_CONTINUE;
    }
    if (amount == 0) {
        return HOOK_CONTINUE;
    }
    if (g_armorHitLink != nullptr) {
        const int points = -amount / kVanillaArmorHitRupees;
        g_armorHitPoints = points;
        amount = -points * int(config_int(g_cvarArmorHit, kVanillaArmorHitRupees));
        g_armorHitLost = std::min(-amount, int(dComIfGs_getRupee()));
    } else if (g_armorDraining && amount == -1) {
        // Each vanilla tick takes 1 Rupee; scale it by the drain speed, carrying the remainder.
        g_armorDrainRemainder += int(config_int(g_cvarArmorDrain, 100));
        amount = -(g_armorDrainRemainder / 100);
        g_armorDrainRemainder %= 100;
    } else if (!g_armorDraining && config_bool(g_cvarScaleHena, true) && at_fishing_hole()) {
        const s32 vanilla = amount;
        amount = static_cast<s32>(-scale(-int64_t(amount)));
        char message[64];
        std::snprintf(message, sizeof(message), "Hena's fee %d -> %d", int(-vanilla), int(-amount));
        svc_log->info(mod_ctx, message);
    }
    return HOOK_CONTINUE;
}

// void daObjMATO_c::getRupee(int): Plumm's fruit game pays for each target hit.
HookAction on_plumm_rupee_pre(ModContext*, void*, void*, void*) {
    g_plummPayout = true;
    return HOOK_CONTINUE;
}

void on_plumm_rupee_post(ModContext*, void*, void*, void*) {
    g_plummPayout = false;
}

// Hena checks the vanilla fee against your wallet before charging (20, 100 or 5). While her
// actor runs, the wallet she reads is mapped so each check passes only with the multiplied fee.

bool is_hena(void* process) {
    return process != nullptr && fpcM_GetName(process) == fpcNm_NPC_HENNA_e;
}

// Gengle (Jovani's cat, actor NPC_NE) drops a Silver Rupee on the ground after you talk to him
// once Jovani is freed. With "Gengle gives Gold Rupees" on, that Rupee is remembered when it's
// created and counts as a Gold Rupee (500) when picked up.
int g_catDepth = 0;
fpc_ProcID g_gengleRupee = fpcM_ERROR_PROCESS_ID_e;
fpc_ProcID g_gengleRupeeLook = fpcM_ERROR_PROCESS_ID_e;  // kept after pickup for its hold-up display

bool is_cat(void* process) {
    return process != nullptr && fpcM_GetName(process) == fpcNm_NPC_NE_e;
}

// fpc_ProcID fopAcM_createItem(const cXyz*, int itemNo, int, int, const csXyz*, const cXyz*, int)
void on_create_item_post(ModContext*, void* args, void* retval, void*) {
    if (g_catDepth > 0 && retval != nullptr &&
        mods::arg<int>(args, 1) == dItemNo_SILVER_RUPEE_e && config_bool(g_cvarJovaniGold, false))
    {
        g_gengleRupee = *static_cast<fpc_ProcID*>(retval);
        g_gengleRupeeLook = g_gengleRupee;
    }
}

// s8 daItemBase_c::getTevFrm(): the Rupee Gengle drops is still a Silver Rupee on the ground, so
// it's drawn with the Gold Rupee's color frame to look gold before it's picked up.
void on_item_tev_frame_post(ModContext*, void* args, void* retval, void*) {
    auto* item = mods::arg<daItemBase_c*>(args, 0);
    if (retval != nullptr && item != nullptr && g_gengleRupeeLook != fpcM_ERROR_PROCESS_ID_e &&
        fopAcM_GetID(item) == g_gengleRupeeLook)
    {
        *static_cast<s8*>(retval) = kGoldTevFrame;
    }
}

fpc_ProcID g_gengleRupee_fwd() {
    return g_gengleRupee;
}

void g_gengleRupee_clear() {
    g_gengleRupee = fpcM_ERROR_PROCESS_ID_e;
}

// int fpcMtd_Execute(const process_method_class*, void* process)
HookAction on_process_execute_pre(ModContext*, void* args, void*, void*) {
    void* process = mods::arg<void*>(args, 1);
    if (is_hena(process)) {
        ++g_henaDepth;
    } else if (is_cat(process)) {
        ++g_catDepth;
    }
    return HOOK_CONTINUE;
}

void on_process_execute_post(ModContext*, void* args, void*, void*) {
    void* process = mods::arg<void*>(args, 1);
    if (is_hena(process)) {
        g_henaDepth = std::max(0, g_henaDepth - 1);
    } else if (is_cat(process)) {
        g_catDepth = std::max(0, g_catDepth - 1);
    }
}

// u16 dComIfGs_getRupee()
void on_get_rupee_post(ModContext*, void*, void* retval, void*) {
    if (g_henaDepth == 0 || retval == nullptr || !config_bool(g_cvarScaleHena, true) ||
        multiplier_percent() == 100)
    {
        return;
    }
    u16& rupees = *static_cast<u16*>(retval);
    u16 seen = 0;
    for (u16 fee : {u16(5), u16(20), u16(100)}) {
        if (rupees >= scale(fee)) {
            seen = fee;
        }
    }
    rupees = seen;
}

// ---------------------------------------------------------------------------------------------
// Malo Mart fundraising (Kakariko)
// ---------------------------------------------------------------------------------------------
//
// The goals (1,000 for the bridge, 2,000 for the Castle Town shop, 200 after the springwater
// deliveries) are read from the fundraising messages themselves (a "remaining" tag that carries
// the goal), so scaling the tag's goal scales both the text and the goal the donation box checks.
// When the goal drops from 2,000 to 200, the game carries over anything given past 1,800; the
// event008 pre-hook does the same with the scaled goals.

constexpr uint16_t kFundGroup = 2;
constexpr uint16_t kFundMessages[] = {0x1909, 0x190C, 0x1911, 0x1918, 0x191C, 0x191D, 0x1921};
constexpr uint16_t kFundTag = 9;  // MSGTAG_FUNDRAISE_REMAIN

bool funds_scaled() {
    return config_bool(g_cvarScaleFunds, true) && multiplier_percent() != 100;
}

int64_t scale_goal(int64_t goal) {
    return std::clamp<int64_t>(scale(goal), 1, 30000);
}

bool on_fund_text(
    ModContext*, const MessageOverrideContext* message, MessageTextData* outText, void*) {
    if (!funds_scaled() || message == nullptr || outText == nullptr ||
        message->original_text == nullptr)
    {
        return false;
    }
    static std::vector<uint8_t> out;
    out.assign(message->original_text, message->original_text + message->original_text_size);
    bool changed = false;
    for (size_t i = 0; i < out.size() && out[i] != 0;) {
        if (out[i] != 0x1A) {
            ++i;
            continue;
        }
        const size_t length = i + 1 < out.size() ? out[i + 1] : 0;
        if (length < 5 || i + length > out.size()) {
            return false;
        }
        const uint16_t tag = uint16_t(out[i + 3] << 8 | out[i + 4]);
        if (tag == kFundTag && length == 9) {
            const int64_t goal = static_cast<int32_t>(read_be_u32(&out[i + 5]));
            const uint32_t scaled = static_cast<uint32_t>(scale_goal(goal));
            out[i + 5] = uint8_t(scaled >> 24);
            out[i + 6] = uint8_t(scaled >> 16);
            out[i + 7] = uint8_t(scaled >> 8);
            out[i + 8] = uint8_t(scaled);
            changed = true;
        }
        i += length;
    }
    if (!changed) {
        return false;
    }
    if (out.empty() || out.back() != 0) {
        out.push_back(0);
    }
    outText->text = out.data();
    outText->text_size = out.size();
    return true;
}

// int dMsgFlow_c::event008(mesg_flow_node_event*, fopAc_ac_c*): with prm0 27 the game turns the
// 2,000 goal into the 200 one: remaining = 2000 - raised; raised = remaining >= 200 ? 0 :
// 200 - remaining. Set "raised" so the vanilla math gives the scaled result.
HookAction on_event_start_pre(ModContext*, void* args, void*, void*) {
    auto* node = mods::arg<mesg_flow_node_event*>(args, 1);
    if (node == nullptr || !funds_scaled()) {
        return HOOK_CONTINUE;
    }
    const uint16_t prm0 = uint16_t(node->params[0] << 8 | node->params[1]);
    if (prm0 != 27) {
        return HOOK_CONTINUE;
    }
    const int64_t remaining = scale_goal(2000) - int64_t(dMsgObject_getFundRaising());
    const int64_t small = scale_goal(200);
    const int64_t result = remaining >= small ? 0 : small - remaining;
    dMsgObject_setFundRaising(static_cast<u16>(result == 0 ? 0 : std::min<int64_t>(1800 + result, 65535)));
    return HOOK_CONTINUE;
}

void install_funds_and_minigames() {
    for (uint16_t id : kFundMessages) {
        MessageOverrideHandle handle = 0;
        if (svc_message->override_message_fn(mod_ctx, kFundGroup, id, MESSAGE_LANGUAGE_ENGLISH,
                on_fund_text, nullptr, &handle) != MOD_OK)
        {
            svc_log->warn(mod_ctx, "a Malo Mart fundraising message could not be updated");
        }
        svc_message->override_message_fn(mod_ctx, kFundGroup, id, MESSAGE_LANGUAGE_JAPANESE,
            on_fund_text, nullptr, &handle);
    }
    if (mods::hook::add_pre<FlowEventStart>(on_event_start_pre) != MOD_OK) {
        svc_log->warn(mod_ctx, "the Castle Town fundraising goal could not be scaled");
    }
    if (mods::hook::add_pre<FlowRemoveRupees>(on_flow_rupees_pre) != MOD_OK ||
        mods::hook::add_pre<FlowAddRupees>(on_flow_rupees_pre) != MOD_OK ||
        mods::hook::add_post<FlowAddRupees>(on_flow_rupees_done) != MOD_OK)
    {
        svc_log->warn(mod_ctx, "Hena's fees and minigame payouts could not be applied");
    }
    if (mods::hook::add_pre<ProcessExecute>(on_process_execute_pre) != MOD_OK ||
        mods::hook::add_post<ProcessExecute>(on_process_execute_post) != MOD_OK ||
        mods::hook::add_post<GetRupee>(on_get_rupee_post) != MOD_OK)
    {
        svc_log->warn(mod_ctx, "Hena still checks her vanilla fees");
    }
    if (mods::hook::add_post<CreateItem>(on_create_item_post) != MOD_OK ||
        mods::hook::add_post<ItemTevFrame>(on_item_tev_frame_post) != MOD_OK) {
        svc_log->warn(mod_ctx, "Gengle's Gold Rupee could not be applied");
    }
    if (mods::hook::add_pre<PlummRupee>(on_plumm_rupee_pre) != MOD_OK ||
        mods::hook::add_post<PlummRupee>(on_plumm_rupee_post) != MOD_OK)
    {
        svc_log->warn(mod_ctx, "Plumm's payouts could not be applied");
    }
}

// Bigger wallets are on in every preset but Vanilla: the economy is balanced around 500 / 1,000 / 2,000 (Dusklight's
// Bigger Wallets option). Only the vanilla capacities are raised, so Dusklight's own option and
// mods such as Custom Capacities that set their own numbers keep working.
bool vanilla_wallets();

void on_rupee_max_post(ModContext*, void* args, void* retval, void*) {
    auto* status = mods::arg<const dSv_player_status_a_c*>(args, 0);
    if (retval == nullptr || status == nullptr || vanilla_wallets()) {
        return;
    }
    u16& max = *static_cast<u16*>(retval);
    switch (status->getWalletSize()) {
    case WALLET: if (max == 300) max = 500; break;
    case BIG_WALLET: if (max == 600) max = 1000; break;
    case GIANT_WALLET: if (max == 1000) max = 2000; break;
    default: break;
    }
}

void install_bigger_wallets() {
    if (mods::hook::add_post<RupeeMax>(on_rupee_max_post) != MOD_OK) {
        svc_log->warn(mod_ctx, "bigger wallets could not be applied; turn on Dusklight's Bigger Wallets");
    }
}

void install_magic_armor() {
    if (mods::hook::add_pre<LinkDamage>(on_link_damage_pre) != MOD_OK ||
        mods::hook::add_post<LinkDamage>(on_link_damage_post) != MOD_OK ||
        mods::hook::add_pre<LinkExecute>(on_link_execute_pre) != MOD_OK ||
        mods::hook::add_post<LinkExecute>(on_link_execute_post) != MOD_OK ||
        mods::hook::add_pre<RupeeCount>(on_rupee_count_pre) != MOD_OK)
    {
        svc_log->warn(mod_ctx, "the Magic Armor settings could not be applied");
    }
    if (mods::hook::add_post<ArmorHeavy>(on_armor_heavy_post) != MOD_OK ||
        mods::hook::add_pre<ArmorNoDamage>(on_armor_no_damage_pre) != MOD_OK ||
        mods::hook::add_post<ArmorNoDamage>(on_armor_no_damage_post) != MOD_OK)
    {
        svc_log->warn(mod_ctx, "the Magic Armor may still turn heavy at 0 Rupees");
    }
}

// ---------------------------------------------------------------------------------------------
// UI
// ---------------------------------------------------------------------------------------------

void on_revamp_changed(
    ModContext*, ConfigVarHandle, const ConfigVarValue* value, const ConfigVarValue*, void*) {
    apply_letter(value != nullptr && value->bool_value);
}

void on_armor_delay_changed(
    ModContext*, ConfigVarHandle, const ConfigVarValue* value, const ConfigVarValue*, void*) {
    apply_armor_letter(value != nullptr && value->bool_value);
}

// ---------------------------------------------------------------------------------------------
// Economy presets
// ---------------------------------------------------------------------------------------------

enum EconomyPreset : int64_t {
    PRESET_POOR, PRESET_STRUGGLING, PRESET_AVERAGE, PRESET_FORTUNATE, PRESET_ENDOWED,
    PRESET_RICH, PRESET_WEALTHY, PRESET_VANILLA, PRESET_CUSTOM, PRESET_COUNT
};
constexpr const char* kPresetLabels[PRESET_COUNT] = {"Poor", "Struggling",
    "Average (real-world inflation)", "Fortunate", "Endowed", "Rich", "Wealthy", "Vanilla",
    "Custom"};
// Before 2.6.0 there was no Vanilla preset and Custom was 7; a saved 7 is moved to Custom once.
constexpr int64_t kOldPresetCustom = 7;
constexpr int64_t kDefaultPreset = PRESET_AVERAGE;

struct PresetValues {
    int64_t pricePercent;  // 0 = real-world inflation
    int64_t dropRate;
    bool biggerDrops;
    int64_t chestSize;  // ChestRupeeSize
    int64_t agitha;  // index into kAgithaRewards
    bool gengleGold;
    int64_t minigamePay;
    int64_t armorDrain;
    int64_t armorHit;
    int64_t armorDrop;
    int64_t armorDefense;
    bool bluePotionDelay;
    bool armorDelay;
};
constexpr PresetValues kPresets[PRESET_CUSTOM] = {
    {250, 25, false, CHEST_SMALLER, 0, false, 25, 200, 20, 0, 25, true, true},     // Poor
    {200, 50, false, CHEST_SMALLER, 1, false, 50, 150, 15, 0, 50, true, true},     // Struggling
    {0, 100, false, CHEST_SAME, 2, true, 100, 0, 10, 25, 75, true, true},       // Average
    {100, 125, false, CHEST_BIGGER, 3, true, 150, 0, 7, 40, 75, false, false},     // Fortunate
    {100, 150, true, CHEST_BIGGER, 3, true, 200, 0, 4, 50, 90, false, false},      // Endowed
    {100, 175, true, CHEST_BIGGER, 4, true, 250, 0, 2, 75, 100, false, false},     // Rich
    {100, 200, true, CHEST_BIGGER, 4, true, 300, 0, 0, 0, 100, false, false},      // Wealthy
    {100, 100, false, CHEST_SAME, 2, false, 100, 100, 10, 0, 100, false, false},  // Vanilla
};

ConfigVarHandle g_cvarPreset = 0;
ConfigVarHandle g_cvarPresetLayout = 0;  // hidden: 2 once saved settings use the 2.6.0 layout
bool g_applyingPreset = false;

void migrate_preset_layout() {
    const int64_t layout = config_int(g_cvarPresetLayout, 0);
    if (layout < 1 && config_int(g_cvarPreset, kDefaultPreset) == kOldPresetCustom) {
        svc_config->set_int(mod_ctx, g_cvarPreset, PRESET_CUSTOM);
    }
    // The old "Bigger Rupees in chests" switch becomes Bigger or Same.
    if (layout < 2 && config_bool(g_cvarChestRupees, false)) {
        svc_config->set_int(mod_ctx, g_cvarChestSize, CHEST_BIGGER);
    }
    if (layout < 2) {
        svc_config->set_int(mod_ctx, g_cvarPresetLayout, 2);
    }
}

int64_t current_preset() {
    return std::clamp<int64_t>(config_int(g_cvarPreset, kDefaultPreset), 0, PRESET_CUSTOM);
}

// The Vanilla preset keeps the vanilla 300 / 600 / 1,000 wallets.
bool vanilla_wallets() {
    return g_cvarPreset != 0 && current_preset() == PRESET_VANILLA;
}

void apply_preset(int64_t preset) {
    if (preset < 0 || preset >= PRESET_CUSTOM) {
        return;
    }
    const PresetValues& v = kPresets[preset];
    g_applyingPreset = true;
    svc_config->set_bool(mod_ctx, g_cvarInflation, v.pricePercent == 0);
    if (v.pricePercent != 0) {
        svc_config->set_int(mod_ctx, g_cvarPercent, v.pricePercent);
    }
    svc_config->set_int(mod_ctx, g_cvarDropRate, v.dropRate);
    svc_config->set_bool(mod_ctx, g_cvarDropBigger, v.biggerDrops);
    svc_config->set_int(mod_ctx, g_cvarChestSize, v.chestSize);
    svc_config->set_int(mod_ctx, g_cvarAgitha, v.agitha);
    svc_config->set_bool(mod_ctx, g_cvarJovaniGold, v.gengleGold);
    svc_config->set_int(mod_ctx, g_cvarMinigamePay, v.minigamePay);
    svc_config->set_int(mod_ctx, g_cvarArmorDrain, v.armorDrain);
    svc_config->set_int(mod_ctx, g_cvarArmorHit, v.armorHit);
    svc_config->set_int(mod_ctx, g_cvarArmorDrop, v.armorDrop);
    svc_config->set_int(mod_ctx, g_cvarArmorDefense, v.armorDefense);
    svc_config->set_bool(mod_ctx, g_cvarRevamp, v.bluePotionDelay);
    svc_config->set_bool(mod_ctx, g_cvarArmorDelay, v.armorDelay);
    g_applyingPreset = false;
}

bool matches_preset(int64_t preset) {
    if (preset < 0 || preset >= PRESET_CUSTOM) {
        return false;
    }
    const PresetValues& v = kPresets[preset];
    const bool inflation = config_bool(g_cvarInflation, false);
    if (inflation != (v.pricePercent == 0) ||
        (v.pricePercent != 0 && config_int(g_cvarPercent, kDefaultPercent) != v.pricePercent))
    {
        return false;
    }
    return config_int(g_cvarDropRate, 100) == v.dropRate &&
           config_bool(g_cvarDropBigger, false) == v.biggerDrops &&
           config_int(g_cvarChestSize, CHEST_SAME) == v.chestSize &&
           config_int(g_cvarAgitha, kAgithaVanilla) == v.agitha &&
           config_bool(g_cvarJovaniGold, false) == v.gengleGold &&
           config_int(g_cvarMinigamePay, 100) == v.minigamePay &&
           config_int(g_cvarArmorDrain, 100) == v.armorDrain &&
           config_int(g_cvarArmorHit, kVanillaArmorHitRupees) == v.armorHit &&
           config_int(g_cvarArmorDrop, 0) == v.armorDrop &&
           config_int(g_cvarArmorDefense, 100) == v.armorDefense &&
           config_bool(g_cvarRevamp, false) == v.bluePotionDelay &&
           config_bool(g_cvarArmorDelay, false) == v.armorDelay;
}

void on_preset_changed(
    ModContext*, ConfigVarHandle, const ConfigVarValue* value, const ConfigVarValue*, void*) {
    if (value != nullptr && !g_applyingPreset) {
        apply_preset(value->int_value);
    }
}

// Changing one of the preset's settings by hand switches the preset to Custom.
void on_preset_setting_changed(
    ModContext*, ConfigVarHandle, const ConfigVarValue*, const ConfigVarValue*, void*) {
    if (g_applyingPreset) {
        return;
    }
    const int64_t preset = current_preset();
    if (preset != PRESET_CUSTOM && !matches_preset(preset)) {
        g_applyingPreset = true;
        svc_config->set_int(mod_ctx, g_cvarPreset, PRESET_CUSTOM);
        g_applyingPreset = false;
    }
}

void install_presets() {
    svc_config->subscribe(mod_ctx, g_cvarPreset, on_preset_changed, nullptr, nullptr);
    const ConfigVarHandle managed[] = {g_cvarInflation, g_cvarPercent, g_cvarDropRate,
        g_cvarDropBigger, g_cvarChestSize, g_cvarAgitha, g_cvarJovaniGold, g_cvarMinigamePay,
        g_cvarArmorDrain, g_cvarArmorHit, g_cvarArmorDrop, g_cvarArmorDefense, g_cvarRevamp,
        g_cvarArmorDelay};
    for (ConfigVarHandle handle : managed) {
        svc_config->subscribe(mod_ctx, handle, on_preset_setting_changed, nullptr, nullptr);
    }
    // Keep the settings in line with the chosen preset (a new install starts on Average).
    const int64_t preset = current_preset();
    if (preset != PRESET_CUSTOM && !matches_preset(preset)) {
        apply_preset(preset);
    }
}

// ---------------------------------------------------------------------------------------------
// Magic Armor details window
// ---------------------------------------------------------------------------------------------

UiElementHandle g_armorSummaryElem = 0;
std::string g_armorSummaryShown;

// One plain line on what the armor does with the current settings, shown in the Mods panel.
std::string armor_summary() {
    const int64_t drain = config_int(g_cvarArmorDrain, 100);
    const int64_t hit = config_int(g_cvarArmorHit, kVanillaArmorHitRupees);
    const int64_t drop = config_int(g_cvarArmorDrop, 0);
    const int64_t defense = config_int(g_cvarArmorDefense, 100);
    std::string text = "Magic Armor: ";
    if (drain == 0 && hit == 0) {
        text += "costs no Rupees";
    } else {
        if (hit > 0) {
            text += std::to_string(hit) + " Rupees per quarter heart";
            if (drop > 0) {
                text += " (" + std::to_string(drop) + "% dropped back)";
            }
            text += ", ";
        } else {
            text += "no Rupees per hit, ";
        }
        text += drain == 0 ? std::string("no drain") : "drain " + std::to_string(drain) + "%";
    }
    text += defense >= 100 ? std::string(", blocks every hit.") :
                             ", blocks " + std::to_string(defense) + "% of each hit.";
    return text;
}

ModResult update_panel(ModContext*, void*, ModError*) {
    if (g_armorSummaryElem != 0) {
        std::string text = armor_summary();
        if (text != g_armorSummaryShown) {
            svc_ui->elem_set_text(mod_ctx, g_armorSummaryElem, text.c_str());
            g_armorSummaryShown = std::move(text);
        }
    }
    return MOD_OK;
}

ModResult build_armor_tab(ModContext*, UiWindowHandle, UiElementHandle pane, UiElementHandle,
    void*, ModError*) {
    svc_ui->pane_add_section(mod_ctx, pane, "Magic Armor");
    UiControlDesc armorDrain = UI_CONTROL_DESC_INIT;
    armorDrain.kind = UI_CONTROL_NUMBER;
    armorDrain.label = "Rupee drain speed (100% is about 3 per second)";
    armorDrain.help_rml =
        "How fast the Magic Armor uses Rupees while worn. 100% is vanilla, about 3 Rupees a "
        "second (1 every 11 frames); 0% turns the drain off.";
    armorDrain.binding = UI_BINDING_CONFIG_VAR;
    armorDrain.config_var = g_cvarArmorDrain;
    armorDrain.min = 0;
    armorDrain.max = 500;
    armorDrain.step = 25;
    armorDrain.suffix = "%";
    svc_ui->pane_add_control(mod_ctx, pane, &armorDrain, nullptr);
    UiControlDesc armorHit = UI_CONTROL_DESC_INIT;
    armorHit.kind = UI_CONTROL_NUMBER;
    armorHit.label = "Rupees lost per quarter heart of damage";
    armorHit.help_rml =
        "Rupees a hit takes instead of hearts, for each quarter heart it would have taken. "
        "Vanilla is 10.";
    armorHit.binding = UI_BINDING_CONFIG_VAR;
    armorHit.config_var = g_cvarArmorHit;
    armorHit.min = 0;
    armorHit.max = 100;
    armorHit.step = 1;
    svc_ui->pane_add_control(mod_ctx, pane, &armorHit, nullptr);
    UiControlDesc armorDrop = UI_CONTROL_DESC_INIT;
    armorDrop.kind = UI_CONTROL_NUMBER;
    armorDrop.label = "Lost Rupees dropped";
    armorDrop.help_rml =
        "Part of the Rupees a hit takes falls around you as Rupees you can pick back up (at most "
        "8 coins per hit). 0% is vanilla.";
    armorDrop.is_disabled = [](ModContext*, void*) {
        return config_int(g_cvarArmorHit, kVanillaArmorHitRupees) == 0;
    };
    armorDrop.binding = UI_BINDING_CONFIG_VAR;
    armorDrop.config_var = g_cvarArmorDrop;
    armorDrop.min = 0;
    armorDrop.max = 100;
    armorDrop.step = 10;
    armorDrop.suffix = "%";
    svc_ui->pane_add_control(mod_ctx, pane, &armorDrop, nullptr);
    UiControlDesc armorDefense = UI_CONTROL_DESC_INIT;
    armorDefense.kind = UI_CONTROL_NUMBER;
    armorDefense.label = "Defense while worn (100% is vanilla)";
    armorDefense.help_rml =
        "How much of each hit the armor blocks. 100% is vanilla: no heart damage while you have "
        "Rupees. At 50%, half of each hit still comes off your hearts (at least a quarter "
        "heart), and you still pay the full Rupee toll. Poor sets 25%, Struggling 50%, Average and Fortunate 75% (with Dusklight's x4 damage, 75% brings hits back to vanilla damage), Endowed 90%.";
    armorDefense.binding = UI_BINDING_CONFIG_VAR;
    armorDefense.config_var = g_cvarArmorDefense;
    armorDefense.min = 0;
    armorDefense.max = 100;
    armorDefense.step = 5;
    armorDefense.suffix = "%";
    svc_ui->pane_add_control(mod_ctx, pane, &armorDefense, nullptr);

    UiControlDesc armorLight = UI_CONTROL_DESC_INIT;
    armorLight.kind = UI_CONTROL_TOGGLE;
    armorLight.label = "No heaviness at 0 Rupees";
    armorLight.help_rml =
        "With no Rupees the armor still goes dormant and stops protecting you, but it no longer "
        "weighs you down: you walk, swim and climb at normal speed. When the armor costs no Rupees (no "
        "Rupees per hit and no drain), it works at 0 Rupees anyway. Not part of any preset.";
    armorLight.is_disabled = [](ModContext*, void*) { return !armor_uses_rupees(); };
    armorLight.binding = UI_BINDING_CONFIG_VAR;
    armorLight.config_var = g_cvarArmorLight;
    svc_ui->pane_add_control(mod_ctx, pane, &armorLight, nullptr);
    return MOD_OK;
}

void open_armor_window() {
    UiTabDesc tab = UI_TAB_DESC_INIT;
    tab.title = "Magic Armor";
    tab.build = build_armor_tab;
    UiWindowDesc window = UI_WINDOW_DESC_INIT;
    window.tabs = &tab;
    window.tab_count = 1;
    if (svc_ui->window_push(mod_ctx, &window, nullptr) != MOD_OK) {
        svc_log->warn(mod_ctx, "could not open the Magic Armor details");
    }
}

ModResult build_panel(ModContext*, UiElementHandle panel, void*, ModError*) {
    g_armorSummaryElem = 0;
    svc_ui->pane_add_section(mod_ctx, panel, "Economy");
    UiControlDesc preset = UI_CONTROL_DESC_INIT;
    preset.kind = UI_CONTROL_DROPDOWN;
    preset.label = "Economy preset";
    preset.help_rml =
        "Sets all the money settings below at once, from Poor to Wealthy. Average (the default) "
        "uses real-world inflation and is tuned for Dusklight's x4 damage. Vanilla plays like the "
        "original game, with the vanilla 300 / 600 / 1,000 wallets. Changing one of the settings "
        "yourself switches to Custom.";
    preset.binding = UI_BINDING_CONFIG_VAR;
    preset.config_var = g_cvarPreset;
    preset.options = kPresetLabels;
    preset.option_count = PRESET_COUNT;
    svc_ui->pane_add_control(mod_ctx, panel, &preset, nullptr);

    svc_ui->pane_add_section(mod_ctx, panel, "Prices");
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_NUMBER;
    control.label = "Vendor price multiplier";
    control.help_rml =
        "200% doubles prices (default), 150% is x1.5. With the mod's bigger wallets "
        "(500 / 1,000 / 2,000), the early game (until the first wallet upgrade) is pricier, and the rest of the "
        "game plays more or less like vanilla. Applies to the next purchase.";
    // While real-world inflation is on, the greyed-out multiplier shows the rate in use; the
    // saved multiplier is left alone and comes back when inflation is turned off.
    control.binding = UI_BINDING_CALLBACKS;
    control.get = [](ModContext*, void*, UiControlValue* out) {
        out->int_value = multiplier_percent();
    };
    control.set = [](ModContext*, void*, const UiControlValue* value) {
        if (!inflation_enabled()) {
            svc_config->set_int(mod_ctx, g_cvarPercent, value->int_value);
        }
    };
    control.is_modified = [](ModContext*, void*) {
        return multiplier_percent() != kDefaultPercent;
    };
    control.min = kMinPercent;
    control.max = kMaxPercent;
    control.step = 25;
    control.suffix = "%";
    control.is_disabled = [](ModContext*, void*) { return inflation_enabled(); };
    svc_ui->pane_add_control(mod_ctx, panel, &control, nullptr);

    UiControlDesc inflation = UI_CONTROL_DESC_INIT;
    inflation.kind = UI_CONTROL_TOGGLE;
    inflation.label = "Real-world inflation (2006 to 2026)";
    inflation.help_rml =
        "Replaces the multiplier above with real inflation since the game came out, by your "
        "game's region: NTSC-U (USA) 167%, PAL (Europe) 154%, NTSC-J (Japan) 119%, Korea 158%.";
    inflation.binding = UI_BINDING_CONFIG_VAR;
    inflation.config_var = g_cvarInflation;
    svc_ui->pane_add_control(mod_ctx, panel, &inflation, nullptr);

    UiControlDesc textPrices = UI_CONTROL_DESC_INIT;
    textPrices.kind = UI_CONTROL_TOGGLE;
    textPrices.label = "Show multiplied prices in dialogue";
    textPrices.help_rml =
        "Prices named in shop and NPC dialogue follow the multiplier (English text). Amounts of "
        "1,000 Rupees or more, prizes and rewards keep their original number.";
    textPrices.binding = UI_BINDING_CONFIG_VAR;
    textPrices.config_var = g_cvarTextPrices;
    svc_ui->pane_add_control(mod_ctx, panel, &textPrices, nullptr);

    UiControlDesc funds = UI_CONTROL_DESC_INIT;
    funds.kind = UI_CONTROL_TOGGLE;
    funds.label = "Malo Mart donation goals follow the multiplier";
    funds.help_rml =
        "The Kakariko fundraising goals (1,000 for the bridge, 2,000 or 200 for the Castle Town "
        "shop) are multiplied like prices, and Malo Mart's text names the new amount.";
    funds.binding = UI_BINDING_CONFIG_VAR;
    funds.config_var = g_cvarScaleFunds;
    svc_ui->pane_add_control(mod_ctx, panel, &funds, nullptr);

    UiControlDesc hena = UI_CONTROL_DESC_INIT;
    hena.kind = UI_CONTROL_TOGGLE;
    hena.label = "Hena's fishing hole fees follow the multiplier";
    hena.help_rml =
        "Fishing (20), the canoe (100) and Rollgoal (5) cost the multiplied price.";
    hena.binding = UI_BINDING_CONFIG_VAR;
    hena.config_var = g_cvarScaleHena;
    svc_ui->pane_add_control(mod_ctx, panel, &hena, nullptr);

    UiControlDesc fillUp = UI_CONTROL_DESC_INIT;
    fillUp.kind = UI_CONTROL_TOGGLE;
    fillUp.label = "Pack choices for arrows";
    fillUp.help_rml =
        "When buying arrows, choose between three packs sized to your quiver: the usual amount, "
        "about half and a full quiver. Bombs are sold as in vanilla. Applies the next time you "
        "enter a shop.";
    fillUp.binding = UI_BINDING_CONFIG_VAR;
    fillUp.config_var = g_cvarFillUp;
    svc_ui->pane_add_control(mod_ctx, panel, &fillUp, nullptr);

    svc_ui->pane_add_section(mod_ctx, panel, "Treasure Chests");
    UiControlDesc chestRupees = UI_CONTROL_DESC_INIT;
    chestRupees.kind = UI_CONTROL_DROPDOWN;
    chestRupees.label = "Rupees in chests";
    chestRupees.help_rml =
        "Rupees found in chests are one size smaller or bigger, along green (1), blue (5), yellow "
        "(10), red (20), purple (50), orange (100), silver (200) and Gold (500). On Smaller, a "
        "green Rupee stays green. Applies to chests you haven't opened yet.";
    chestRupees.binding = UI_BINDING_CONFIG_VAR;
    chestRupees.config_var = g_cvarChestSize;
    chestRupees.options = kChestSizeLabels;
    chestRupees.option_count = CHEST_SIZE_COUNT;
    svc_ui->pane_add_control(mod_ctx, panel, &chestRupees, nullptr);

    svc_ui->pane_add_section(mod_ctx, panel, "Rupee Drops");
    UiControlDesc dropRate = UI_CONTROL_DESC_INIT;
    dropRate.kind = UI_CONTROL_NUMBER;
    dropRate.label = "Rupee drop rate (100% is vanilla)";
    dropRate.help_rml =
        "How often grass, pots, rocks and enemies drop Rupees. 50% is half as often, 200% twice "
        "as often (taken from drops that would have been nothing). Hearts and ammo are not "
        "changed.";
    dropRate.binding = UI_BINDING_CONFIG_VAR;
    dropRate.config_var = g_cvarDropRate;
    dropRate.min = 0;
    dropRate.max = 500;
    dropRate.step = 25;
    dropRate.suffix = "%";
    svc_ui->pane_add_control(mod_ctx, panel, &dropRate, nullptr);
    UiControlDesc dropBigger = UI_CONTROL_DESC_INIT;
    dropBigger.kind = UI_CONTROL_TOGGLE;
    dropBigger.label = "Bigger Rupee drops";
    dropBigger.help_rml =
        "Rupees from grass, pots, rocks and enemies are one size up: green becomes blue, blue "
        "becomes yellow, yellow becomes red, and so on up to silver.";
    dropBigger.binding = UI_BINDING_CONFIG_VAR;
    dropBigger.config_var = g_cvarDropBigger;
    svc_ui->pane_add_control(mod_ctx, panel, &dropBigger, nullptr);

    svc_ui->pane_add_section(mod_ctx, panel, "Minigames");
    UiControlDesc minigame = UI_CONTROL_DESC_INIT;
    minigame.kind = UI_CONTROL_NUMBER;
    minigame.label = "Minigame payouts (100% is vanilla)";
    minigame.help_rml =
        "Rupees paid by Plumm's fruit game, Hena's Rollgoal and fishing up junk at the fishing "
        "hole. 0% pays nothing.";
    minigame.binding = UI_BINDING_CONFIG_VAR;
    minigame.config_var = g_cvarMinigamePay;
    minigame.min = 0;
    minigame.max = 500;
    minigame.step = 25;
    minigame.suffix = "%";
    svc_ui->pane_add_control(mod_ctx, panel, &minigame, nullptr);

    svc_ui->pane_add_section(mod_ctx, panel, "Jovani");
    UiControlDesc jovaniGold = UI_CONTROL_DESC_INIT;
    jovaniGold.kind = UI_CONTROL_TOGGLE;
    jovaniGold.label = "Gengle gives Gold Rupees";
    jovaniGold.help_rml =
        "Once Jovani is freed, his cat Gengle gives a Gold Rupee (500) instead of a silver Rupee "
        "(200).";
    jovaniGold.binding = UI_BINDING_CONFIG_VAR;
    jovaniGold.config_var = g_cvarJovaniGold;
    svc_ui->pane_add_control(mod_ctx, panel, &jovaniGold, nullptr);

    svc_ui->pane_add_section(mod_ctx, panel, "Magic Armor");
    UiControlDesc armorDelay = UI_CONTROL_DESC_INIT;
    armorDelay.kind = UI_CONTROL_TOGGLE;
    armorDelay.label = "Magic Armor Delay (on sale after the Temple of Time)";
    armorDelay.help_rml =
        "The Castle Town Malo Mart doesn't sell the Magic Armor until the Temple of Time is "
        "cleared; then Malo Mart sends you a letter.";
    armorDelay.binding = UI_BINDING_CONFIG_VAR;
    armorDelay.config_var = g_cvarArmorDelay;
    svc_ui->pane_add_control(mod_ctx, panel, &armorDelay, nullptr);
    svc_ui->pane_add_text(mod_ctx, panel, armor_summary().c_str(), &g_armorSummaryElem);
    g_armorSummaryShown = armor_summary();
    UiControlDesc armorDetails = UI_CONTROL_DESC_INIT;
    armorDetails.kind = UI_CONTROL_BUTTON;
    armorDetails.label = "Magic Armor details";
    armorDetails.on_pressed = [](ModContext*, void*) { open_armor_window(); };
    svc_ui->pane_add_control(mod_ctx, panel, &armorDetails, nullptr);

    svc_ui->pane_add_section(mod_ctx, panel, "Golden Bugs");
    UiControlDesc bugCatch = UI_CONTROL_DESC_INIT;
    bugCatch.kind = UI_CONTROL_TOGGLE;
    bugCatch.label = "Catch bugs with the clawshot or boomerang";
    bugCatch.help_rml =
        "A golden bug grabbed by the clawshot or the boomerang is caught as soon as it reaches "
        "you, without picking it up.";
    bugCatch.binding = UI_BINDING_CONFIG_VAR;
    bugCatch.config_var = g_cvarBugCatch;
    svc_ui->pane_add_control(mod_ctx, panel, &bugCatch, nullptr);
    UiControlDesc bugGone = UI_CONTROL_DESC_INIT;
    bugGone.kind = UI_CONTROL_TOGGLE;
    bugGone.label = "Caught bugs stay gone";
    bugGone.help_rml =
        "Once a golden bug is in your collection, it no longer appears in Hyrule. Applies the "
        "next time its area loads.";
    bugGone.binding = UI_BINDING_CONFIG_VAR;
    bugGone.config_var = g_cvarBugGone;
    svc_ui->pane_add_control(mod_ctx, panel, &bugGone, nullptr);

    static const char* agithaOptions[std::size(kAgithaRewards)];
    for (size_t i = 0; i < std::size(kAgithaRewards); ++i) {
        agithaOptions[i] = kAgithaRewards[i].label;
    }
    UiControlDesc agitha = UI_CONTROL_DESC_INIT;
    agitha.kind = UI_CONTROL_DROPDOWN;  // SELECT needs a help pane, which the Mods menu lacks
    agitha.label = "Agitha's rewards";
    agitha.help_rml =
        "The Rupee Agitha gives for a single bug / for completing a pair. Vanilla is a purple "
        "Rupee (50) and an orange Rupee (100). Her wallet rewards are unchanged.";
    agitha.binding = UI_BINDING_CONFIG_VAR;
    agitha.config_var = g_cvarAgitha;
    agitha.options = agithaOptions;
    agitha.option_count = std::size(agithaOptions);
    svc_ui->pane_add_control(mod_ctx, panel, &agitha, nullptr);

    svc_ui->pane_add_section(mod_ctx, panel, "Blue Potion");
    UiControlDesc toggle = UI_CONTROL_DESC_INIT;
    toggle.kind = UI_CONTROL_TOGGLE;
    toggle.label = kRevampLabel;
    toggle.help_rml = kRevampDescription;
    toggle.binding = UI_BINDING_CONFIG_VAR;
    toggle.config_var = g_cvarRevamp;
    svc_ui->pane_add_control(mod_ctx, panel, &toggle, nullptr);
    svc_ui->pane_add_text(mod_ctx, panel, kRevampDescription, nullptr);
    return MOD_OK;
}

ModResult register_config(ModError* error) {
    ConfigVarDesc percent = CONFIG_VAR_DESC_INIT;
    percent.name = "priceMultiplierPercent";
    percent.type = CONFIG_VAR_INT;
    percent.default_int = kDefaultPercent;
    if (svc_config->register_var(mod_ctx, &percent, &g_cvarPercent) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to register price multiplier setting");
    }
    ConfigVarDesc inflation = CONFIG_VAR_DESC_INIT;
    inflation.name = "realWorldInflation";
    inflation.type = CONFIG_VAR_BOOL;
    inflation.default_bool = true;
    if (svc_config->register_var(mod_ctx, &inflation, &g_cvarInflation) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to register inflation setting");
    }
    ConfigVarDesc fillUp = CONFIG_VAR_DESC_INIT;
    fillUp.name = "fillUpAmmo";
    fillUp.type = CONFIG_VAR_BOOL;
    fillUp.default_bool = true;
    if (svc_config->register_var(mod_ctx, &fillUp, &g_cvarFillUp) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to register pack choice setting");
    }
    ConfigVarDesc textPrices = CONFIG_VAR_DESC_INIT;
    textPrices.name = "scaleTextPrices";
    textPrices.type = CONFIG_VAR_BOOL;
    textPrices.default_bool = true;
    if (svc_config->register_var(mod_ctx, &textPrices, &g_cvarTextPrices) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to register dialogue price setting");
    }
    ConfigVarDesc bugCatch = CONFIG_VAR_DESC_INIT;
    bugCatch.name = "catchBugsOnHit";
    bugCatch.type = CONFIG_VAR_BOOL;
    bugCatch.default_bool = true;
    ConfigVarDesc bugGone = CONFIG_VAR_DESC_INIT;
    bugGone.name = "caughtBugsStayGone";
    bugGone.type = CONFIG_VAR_BOOL;
    bugGone.default_bool = true;
    if (svc_config->register_var(mod_ctx, &bugCatch, &g_cvarBugCatch) != MOD_OK ||
        svc_config->register_var(mod_ctx, &bugGone, &g_cvarBugGone) != MOD_OK)
    {
        return mods::set_error(error, MOD_ERROR, "failed to register golden bug settings");
    }
    ConfigVarDesc chestRupees = CONFIG_VAR_DESC_INIT;
    chestRupees.name = "biggerChestRupees";
    chestRupees.type = CONFIG_VAR_BOOL;
    chestRupees.default_bool = false;
    if (svc_config->register_var(mod_ctx, &chestRupees, &g_cvarChestRupees) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to register chest Rupee setting");
    }
    struct IntVar {
        const char* name;
        ConfigVarType type;
        int64_t default_int;
        ConfigVarHandle* handle;
    };
    const IntVar extraVars[] = {
        {"jovaniGoldRupee", CONFIG_VAR_BOOL, 1, &g_cvarJovaniGold},
        {"rupeeDropRate", CONFIG_VAR_INT, 100, &g_cvarDropRate},
        {"biggerRupeeDrops", CONFIG_VAR_BOOL, 0, &g_cvarDropBigger},
        {"armorDrainPercent", CONFIG_VAR_INT, 0, &g_cvarArmorDrain},
        {"armorRupeesPerDamage", CONFIG_VAR_INT, kVanillaArmorHitRupees, &g_cvarArmorHit},
        {"armorDropPercent", CONFIG_VAR_INT, 25, &g_cvarArmorDrop},
        {"armorDefensePercent", CONFIG_VAR_INT, 75, &g_cvarArmorDefense},
        {"armorStaysLight", CONFIG_VAR_BOOL, 0, &g_cvarArmorLight},
        {"scaleFundraising", CONFIG_VAR_BOOL, 1, &g_cvarScaleFunds},
        {"scaleHenaFees", CONFIG_VAR_BOOL, 1, &g_cvarScaleHena},
        {"minigamePayoutPercent", CONFIG_VAR_INT, 100, &g_cvarMinigamePay},
        {"economyPreset", CONFIG_VAR_INT, kDefaultPreset, &g_cvarPreset},
        {"presetLayout", CONFIG_VAR_INT, 0, &g_cvarPresetLayout},
        {"chestRupeeSize", CONFIG_VAR_INT, CHEST_SAME, &g_cvarChestSize},
    };
    for (const IntVar& var : extraVars) {
        ConfigVarDesc desc = CONFIG_VAR_DESC_INIT;
        desc.name = var.name;
        desc.type = var.type;
        desc.default_int = var.default_int;
        desc.default_bool = var.default_int != 0;
        if (svc_config->register_var(mod_ctx, &desc, var.handle) != MOD_OK) {
            return mods::set_error(error, MOD_ERROR, "failed to register Jovani and Magic Armor settings");
        }
    }
    migrate_preset_layout();
    ConfigVarDesc agitha = CONFIG_VAR_DESC_INIT;
    agitha.name = "agithaRewards";
    agitha.type = CONFIG_VAR_INT;
    agitha.default_int = kAgithaVanilla;
    if (svc_config->register_var(mod_ctx, &agitha, &g_cvarAgitha) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to register Agitha reward setting");
    }
    ConfigVarDesc revamp = CONFIG_VAR_DESC_INIT;
    revamp.name = "revampBluePotion";
    revamp.type = CONFIG_VAR_BOOL;
    revamp.default_bool = true;
    if (svc_config->register_var(mod_ctx, &revamp, &g_cvarRevamp) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to register Blue Potion Delay setting");
    }
    svc_config->subscribe(mod_ctx, g_cvarRevamp, on_revamp_changed, nullptr, nullptr);
    ConfigVarDesc armorDelay = CONFIG_VAR_DESC_INIT;
    armorDelay.name = "delayMagicArmor";
    armorDelay.type = CONFIG_VAR_BOOL;
    armorDelay.default_bool = true;
    if (svc_config->register_var(mod_ctx, &armorDelay, &g_cvarArmorDelay) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to register Magic Armor Delay setting");
    }
    svc_config->subscribe(mod_ctx, g_cvarArmorDelay, on_armor_delay_changed, nullptr, nullptr);

    return MOD_OK;
}

}  // namespace

extern "C" {
MOD_EXPORT ModResult mod_initialize(ModError* error) {
    forget_all();
    if (register_config(error) != MOD_OK) {
        return MOD_ERROR;
    }

    if (mods::hook::add_post<FlowRupeeCheck>(on_rupee_check_post) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to hook shop rupee check");
    }
    if (mods::hook::add_post<FlowRemoveRupees>(on_remove_rupees_post) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to hook shop payment");
    }
    if (mods::hook::add_pre<AddTotalPrice>(on_add_total_price_pre) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to hook total price");
    }
    if (mods::hook::add_post<ShopItemTagCreate>(on_tag_create_post) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to hook shop item creation");
    }
    if (mods::hook::add_pre<ShopItemTagExecute>(on_tag_execute_pre) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to hook shop item update");
    }
    if (mods::hook::add_post<ShopSearchItems>(on_shop_search_items_post) != MOD_OK) {
        svc_log->warn(mod_ctx, "sold-out signs may show the vanilla text");
    }
    if (mods::hook::add_post<ShopItemArcname>(on_shop_item_arcname_post) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to hook shop item model");
    }
    if (mods::hook::add_pre<MsgStringGet>(on_msg_string_pre) != MOD_OK ||
        mods::hook::add_post<MsgStringGet>(on_msg_string_post) != MOD_OK ||
        mods::hook::add_pre<MsgStringGetPage>(on_msg_string_pre) != MOD_OK ||
        mods::hook::add_post<MsgStringGetPage>(on_msg_string_post) != MOD_OK)
    {
        return mods::set_error(error, MOD_ERROR, "failed to hook letter text");
    }
    if (mods::hook::add_pre<InsectGetDemo>(on_insect_demo_pre) != MOD_OK ||
        mods::hook::add_pre<BoomerangCatch>(on_boomerang_catch_pre) != MOD_OK ||
        mods::hook::add_post<BoomerangCarry>(on_boomerang_carry_post) != MOD_OK)
    {
        return mods::set_error(error, MOD_ERROR, "failed to hook golden bugs");
    }
    if (install_gold_rupee() != MOD_OK) {
        svc_log->warn(mod_ctx, "the Gold Rupee could not be added");
    }
    install_magic_armor();
    install_bigger_wallets();
    install_presets();
    if (mods::hook::add_post<DropTableItem>(on_drop_table_item_post) != MOD_OK) {
        svc_log->warn(mod_ctx, "the Rupee drop settings could not be applied");
    }
    if (svc_item->set_check_resolver(mod_ctx, nullptr, on_check_reward, nullptr, nullptr) != MOD_OK) {
        svc_log->warn(mod_ctx, "Agitha's rewards and chest Rupees could not be changed");
    }
    if (mods::hook::add_post<MsgLetterName>(on_letter_name_post) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to hook letter sender");
    }

    // The pack choice and the letter are nice-to-haves: if they fail, log and keep going.
    if (register_ammo_flow_callbacks() != MOD_OK) {
        svc_log->warn(mod_ctx, "could not add the pack choice for arrows");
    }
    register_price_text();
    register_armor_text();
    register_capacity_text();
    if (build_letter_messages() != MOD_OK) {
        svc_log->warn(mod_ctx, "could not register the Malo Mart letter");
    }
    apply_letter(revamp_enabled());
    apply_armor_letter(armor_delay_enabled());
    register_malo_opening_letter();
    install_funds_and_minigames();

    UiModsPanelDesc panel = UI_MODS_PANEL_DESC_INIT;
    panel.build = build_panel;
    panel.update = update_panel;
    svc_ui->register_mods_panel(mod_ctx, &panel);

    char message[96];
    std::snprintf(message, sizeof(message), "vendor prices at %d%%, Blue Potion Delay %s",
        int(multiplier_percent()), revamp_enabled() ? "on" : "off");
    svc_log->info(mod_ctx, message);
    return MOD_OK;
}

MOD_EXPORT ModResult mod_update(ModError*) {
    watch_bugs();
    return MOD_OK;
}

MOD_EXPORT ModResult mod_shutdown(ModError*) {
    apply_letter(false);
    apply_armor_letter(false);
    forget_all();
    return MOD_OK;
}
}

/************************************************************************
 *
 *  xmdv - Emoji Shortcodes
 *
 *  FILE:      Emoji.cpp
 *
 *  PURPOSE:   The shortcode table (names as GitHub spells them) and the
 *             replacement used on ordinary text; code is never touched.
 *             Port of WinMDV src/emoji.cpp, in UTF-8.
 *
 *  Update:    2026.11 Ported from WinMDV
 *
 ************************************************************************/

#include "core/Emoji.h"

#include <unordered_map>

namespace xmdv::core {

namespace {

struct Entry {
    std::string_view name;
    std::string_view emoji;
};

constexpr Entry Table[] = {
    // Faces
    {"smile", "😄"}, {"smiley", "😃"}, {"grinning", "😀"}, {"grin", "😁"}, {"laughing", "😆"},
    {"satisfied", "😆"}, {"joy", "😂"}, {"rofl", "🤣"}, {"sweat_smile", "😅"}, {"blush", "😊"},
    {"innocent", "😇"}, {"slightly_smiling_face", "🙂"}, {"upside_down_face", "🙃"}, {"wink", "😉"},
    {"relieved", "😌"}, {"heart_eyes", "😍"}, {"kissing_heart", "😘"}, {"kissing", "😗"},
    {"relaxed", "☺️"}, {"yum", "😋"}, {"stuck_out_tongue", "😛"}, {"stuck_out_tongue_winking_eye", "😜"},
    {"zany_face", "🤪"}, {"sunglasses", "😎"}, {"nerd_face", "🤓"}, {"monocle_face", "🧐"},
    {"star_struck", "🤩"}, {"partying_face", "🥳"}, {"hugs", "🤗"}, {"thinking", "🤔"},
    {"shushing_face", "🤫"}, {"zipper_mouth_face", "🤐"}, {"money_mouth_face", "🤑"},
    {"neutral_face", "😐"}, {"expressionless", "😑"}, {"no_mouth", "😶"}, {"smirk", "😏"},
    {"unamused", "😒"}, {"roll_eyes", "🙄"}, {"grimacing", "😬"}, {"lying_face", "🤥"},
    {"pensive", "😔"}, {"sleepy", "😪"}, {"sleeping", "😴"}, {"mask", "😷"},
    {"face_with_thermometer", "🤒"}, {"face_with_head_bandage", "🤕"}, {"nauseated_face", "🤢"},
    {"vomiting_face", "🤮"}, {"sneezing_face", "🤧"}, {"hot_face", "🥵"}, {"cold_face", "🥶"},
    {"woozy_face", "🥴"}, {"dizzy_face", "😵"}, {"exploding_head", "🤯"}, {"cowboy_hat_face", "🤠"},
    {"confused", "😕"}, {"worried", "😟"}, {"slightly_frowning_face", "🙁"}, {"frowning_face", "☹️"},
    {"open_mouth", "😮"}, {"hushed", "😯"}, {"astonished", "😲"}, {"flushed", "😳"},
    {"pleading_face", "🥺"}, {"cry", "😢"}, {"sob", "😭"}, {"scream", "😱"}, {"confounded", "😖"},
    {"persevere", "😣"}, {"disappointed", "😞"}, {"sweat", "😓"}, {"weary", "😩"},
    {"tired_face", "😫"}, {"yawning_face", "🥱"}, {"triumph", "😤"}, {"rage", "😡"}, {"angry", "😠"},
    {"smiling_imp", "😈"}, {"imp", "👿"}, {"skull", "💀"}, {"hankey", "💩"}, {"poop", "💩"},
    {"clown_face", "🤡"}, {"japanese_ogre", "👹"}, {"ghost", "👻"}, {"alien", "👽"}, {"robot", "🤖"},
    {"see_no_evil", "🙈"}, {"hear_no_evil", "🙉"}, {"speak_no_evil", "🙊"}, {"smiley_cat", "😺"},
    // Hearts and symbols of feeling
    {"heart", "❤️"}, {"orange_heart", "🧡"}, {"yellow_heart", "💛"}, {"green_heart", "💚"},
    {"blue_heart", "💙"}, {"purple_heart", "💜"}, {"black_heart", "🖤"}, {"white_heart", "🤍"},
    {"brown_heart", "🤎"}, {"broken_heart", "💔"}, {"heavy_heart_exclamation", "❣️"},
    {"two_hearts", "💕"}, {"revolving_hearts", "💞"}, {"heartbeat", "💓"}, {"heartpulse", "💗"},
    {"sparkling_heart", "💖"}, {"cupid", "💘"}, {"gift_heart", "💝"}, {"100", "💯"}, {"anger", "💢"},
    {"boom", "💥"}, {"collision", "💥"}, {"dizzy", "💫"}, {"sweat_drops", "💦"}, {"zzz", "💤"},
    {"speech_balloon", "💬"}, {"thought_balloon", "💭"},
    // Hands and people
    {"wave", "👋"}, {"raised_back_of_hand", "🤚"}, {"raised_hand", "✋"}, {"hand", "✋"},
    {"vulcan_salute", "🖖"}, {"ok_hand", "👌"}, {"v", "✌️"}, {"crossed_fingers", "🤞"},
    {"metal", "🤘"}, {"call_me_hand", "🤙"}, {"point_left", "👈"}, {"point_right", "👉"},
    {"point_up_2", "👆"}, {"point_down", "👇"}, {"point_up", "☝️"}, {"+1", "👍"},
    {"thumbsup", "👍"}, {"-1", "👎"}, {"thumbsdown", "👎"}, {"fist", "✊"}, {"facepunch", "👊"},
    {"punch", "👊"}, {"fist_oncoming", "👊"}, {"clap", "👏"}, {"raised_hands", "🙌"},
    {"open_hands", "👐"}, {"handshake", "🤝"}, {"pray", "🙏"}, {"writing_hand", "✍️"},
    {"nail_care", "💅"}, {"selfie", "🤳"}, {"muscle", "💪"}, {"brain", "🧠"}, {"eyes", "👀"},
    {"eye", "👁️"}, {"ear", "👂"}, {"nose", "👃"}, {"tongue", "👅"}, {"lips", "👄"},
    {"footprints", "👣"}, {"baby", "👶"}, {"boy", "👦"}, {"girl", "👧"}, {"man", "👨"},
    {"woman", "👩"}, {"older_man", "👴"}, {"older_woman", "👵"}, {"family", "👪"},
    {"couple", "👫"}, {"bust_in_silhouette", "👤"}, {"busts_in_silhouette", "👥"}, {"bow", "🙇"},
    {"facepalm", "🤦"}, {"shrug", "🤷"}, {"technologist", "🧑‍💻"}, {"man_technologist", "👨‍💻"},
    {"woman_technologist", "👩‍💻"}, {"construction_worker", "👷"}, {"runner", "🏃"},
    {"running", "🏃"}, {"walking", "🚶"}, {"dancer", "💃"},
    // Nature and weather
    {"fire", "🔥"}, {"star", "⭐"}, {"star2", "🌟"}, {"sparkles", "✨"}, {"zap", "⚡"},
    {"sunny", "☀️"}, {"partly_sunny", "⛅"}, {"cloud", "☁️"}, {"umbrella", "☔"},
    {"snowflake", "❄️"}, {"snowman", "⛄"}, {"droplet", "💧"}, {"cyclone", "🌀"}, {"foggy", "🌁"},
    {"rainbow", "🌈"}, {"ocean", "🌊"}, {"crescent_moon", "🌙"}, {"earth_africa", "🌍"},
    {"earth_americas", "🌎"}, {"earth_asia", "🌏"}, {"globe_with_meridians", "🌐"},
    {"world_map", "🗺️"}, {"mountain", "⛰️"}, {"volcano", "🌋"}, {"camping", "🏕️"},
    {"beach_umbrella", "🏖️"}, {"desert", "🏜️"}, {"sunrise", "🌅"}, {"night_with_stars", "🌃"},
    {"milky_way", "🌌"}, {"seedling", "🌱"}, {"evergreen_tree", "🌲"}, {"deciduous_tree", "🌳"},
    {"palm_tree", "🌴"}, {"cactus", "🌵"}, {"four_leaf_clover", "🍀"}, {"maple_leaf", "🍁"},
    {"fallen_leaf", "🍂"}, {"leaves", "🍃"}, {"rose", "🌹"}, {"sunflower", "🌻"}, {"tulip", "🌷"},
    {"cherry_blossom", "🌸"}, {"mushroom", "🍄"}, {"microbe", "🦠"},
    // Animals
    {"dog", "🐶"}, {"cat", "🐱"}, {"mouse", "🐭"}, {"rabbit", "🐰"}, {"fox_face", "🦊"},
    {"bear", "🐻"}, {"panda_face", "🐼"}, {"koala", "🐨"}, {"tiger", "🐯"}, {"lion", "🦁"},
    {"cow", "🐮"}, {"pig", "🐷"}, {"frog", "🐸"}, {"monkey_face", "🐵"}, {"chicken", "🐔"},
    {"penguin", "🐧"}, {"bird", "🐦"}, {"owl", "🦉"}, {"snake", "🐍"}, {"turtle", "🐢"},
    {"octopus", "🐙"}, {"whale", "🐳"}, {"dolphin", "🐬"}, {"fish", "🐟"}, {"crab", "🦀"},
    {"bug", "🐛"}, {"ant", "🐜"}, {"bee", "🐝"}, {"honeybee", "🐝"}, {"beetle", "🪲"},
    {"lady_beetle", "🐞"}, {"butterfly", "🦋"}, {"spider", "🕷️"}, {"unicorn", "🦄"},
    // Food and drink
    {"apple", "🍎"}, {"green_apple", "🍏"}, {"banana", "🍌"}, {"grapes", "🍇"},
    {"watermelon", "🍉"}, {"lemon", "🍋"}, {"cherries", "🍒"}, {"strawberry", "🍓"}, {"peach", "🍑"},
    {"pineapple", "🍍"}, {"tomato", "🍅"}, {"avocado", "🥑"}, {"carrot", "🥕"}, {"corn", "🌽"},
    {"hot_pepper", "🌶️"}, {"bread", "🍞"}, {"cheese", "🧀"}, {"hamburger", "🍔"}, {"fries", "🍟"},
    {"pizza", "🍕"}, {"hotdog", "🌭"}, {"taco", "🌮"}, {"burrito", "🌯"}, {"popcorn", "🍿"},
    {"sushi", "🍣"}, {"ramen", "🍜"}, {"spaghetti", "🍝"}, {"cake", "🍰"}, {"birthday", "🎂"},
    {"cookie", "🍪"}, {"doughnut", "🍩"}, {"chocolate_bar", "🍫"}, {"candy", "🍬"},
    {"coffee", "☕"}, {"tea", "🍵"}, {"beer", "🍺"}, {"beers", "🍻"}, {"wine_glass", "🍷"},
    {"cocktail", "🍸"}, {"champagne", "🍾"},
    // Activities and celebrations
    {"soccer", "⚽"}, {"basketball", "🏀"}, {"football", "🏈"}, {"baseball", "⚾"},
    {"tennis", "🎾"}, {"golf", "⛳"}, {"bowling", "🎳"}, {"trophy", "🏆"}, {"medal_sports", "🏅"},
    {"1st_place_medal", "🥇"}, {"2nd_place_medal", "🥈"}, {"3rd_place_medal", "🥉"}, {"dart", "🎯"},
    {"video_game", "🎮"}, {"joystick", "🕹️"}, {"game_die", "🎲"}, {"jigsaw", "🧩"}, {"art", "🎨"},
    {"musical_note", "🎵"}, {"notes", "🎶"}, {"headphones", "🎧"}, {"microphone", "🎤"},
    {"guitar", "🎸"}, {"movie_camera", "🎥"}, {"clapper", "🎬"}, {"ticket", "🎫"}, {"tada", "🎉"},
    {"confetti_ball", "🎊"}, {"balloon", "🎈"}, {"gift", "🎁"}, {"ribbon", "🎀"},
    {"christmas_tree", "🎄"}, {"jack_o_lantern", "🎃"}, {"crown", "👑"}, {"tophat", "🎩"},
    {"mortar_board", "🎓"}, {"eyeglasses", "👓"}, {"dark_sunglasses", "🕶️"}, {"necktie", "👔"},
    {"shirt", "👕"}, {"tshirt", "👕"}, {"jeans", "👖"}, {"lipstick", "💄"}, {"ring", "💍"},
    {"gem", "💎"},
    // Travel and places
    {"car", "🚗"}, {"taxi", "🚕"}, {"bus", "🚌"}, {"truck", "🚚"}, {"bike", "🚲"},
    {"train2", "🚆"}, {"airplane", "✈️"}, {"rocket", "🚀"}, {"ship", "🚢"}, {"anchor", "⚓"},
    {"construction", "🚧"}, {"rotating_light", "🚨"}, {"traffic_light", "🚥"},
    {"vertical_traffic_light", "🚦"}, {"checkered_flag", "🏁"}, {"triangular_flag_on_post", "🚩"},
    {"white_flag", "🏳️"}, {"black_flag", "🏴"}, {"rainbow_flag", "🏳️‍🌈"}, {"pirate_flag", "🏴‍☠️"},
    {"house", "🏠"}, {"office", "🏢"}, {"hospital", "🏥"}, {"school", "🏫"}, {"satellite", "📡"},
    // Objects
    {"watch", "⌚"}, {"iphone", "📱"}, {"computer", "💻"}, {"keyboard", "⌨️"},
    {"desktop_computer", "🖥️"}, {"printer", "🖨️"}, {"computer_mouse", "🖱️"}, {"floppy_disk", "💾"},
    {"cd", "💿"}, {"dvd", "📀"}, {"camera", "📷"}, {"tv", "📺"}, {"radio", "📻"},
    {"telephone_receiver", "📞"}, {"phone", "☎️"}, {"telephone", "☎️"}, {"battery", "🔋"},
    {"electric_plug", "🔌"}, {"bulb", "💡"}, {"flashlight", "🔦"}, {"candle", "🕯️"},
    {"moneybag", "💰"}, {"dollar", "💵"}, {"credit_card", "💳"}, {"wrench", "🔧"}, {"hammer", "🔨"},
    {"hammer_and_wrench", "🛠️"}, {"nut_and_bolt", "🔩"}, {"gear", "⚙️"}, {"toolbox", "🧰"},
    {"magnet", "🧲"}, {"bricks", "🧱"}, {"abacus", "🧮"}, {"axe", "🪓"}, {"bomb", "💣"},
    {"hocho", "🔪"}, {"knife", "🔪"}, {"dagger", "🗡️"}, {"crossed_swords", "⚔️"}, {"shield", "🛡️"},
    {"bow_and_arrow", "🏹"}, {"link", "🔗"}, {"chains", "⛓️"}, {"paperclip", "📎"},
    {"scissors", "✂️"}, {"lock", "🔒"}, {"unlock", "🔓"}, {"lock_with_ink_pen", "🔏"},
    {"closed_lock_with_key", "🔐"}, {"key", "🔑"}, {"old_key", "🗝️"}, {"mag", "🔍"},
    {"mag_right", "🔎"}, {"microscope", "🔬"}, {"telescope", "🔭"}, {"test_tube", "🧪"},
    {"dna", "🧬"}, {"pill", "💊"}, {"syringe", "💉"}, {"package", "📦"}, {"mailbox", "📫"},
    {"email", "📧"}, {"envelope", "✉️"}, {"inbox_tray", "📥"}, {"outbox_tray", "📤"},
    {"memo", "📝"}, {"pencil", "📝"}, {"pencil2", "✏️"}, {"pen", "🖊️"}, {"book", "📖"},
    {"open_book", "📖"}, {"books", "📚"}, {"notebook", "📓"}, {"ledger", "📒"},
    {"closed_book", "📕"}, {"green_book", "📗"}, {"blue_book", "📘"}, {"orange_book", "📙"},
    {"page_facing_up", "📄"}, {"page_with_curl", "📃"}, {"bookmark", "🔖"}, {"bookmark_tabs", "📑"},
    {"label", "🏷️"}, {"newspaper", "📰"}, {"clipboard", "📋"}, {"calendar", "📆"}, {"date", "📅"},
    {"card_index", "📇"}, {"chart_with_upwards_trend", "📈"}, {"chart_with_downwards_trend", "📉"},
    {"bar_chart", "📊"}, {"pushpin", "📌"}, {"round_pushpin", "📍"}, {"straight_ruler", "📏"},
    {"triangular_ruler", "📐"}, {"file_folder", "📁"}, {"open_file_folder", "📂"},
    {"card_file_box", "🗃️"}, {"wastebasket", "🗑️"}, {"hourglass", "⌛"},
    {"hourglass_flowing_sand", "⏳"}, {"alarm_clock", "⏰"}, {"stopwatch", "⏱️"},
    {"timer_clock", "⏲️"}, {"bell", "🔔"}, {"no_bell", "🔕"}, {"loudspeaker", "📢"}, {"mega", "📣"},
    {"mute", "🔇"}, {"speaker", "🔈"}, {"sound", "🔉"}, {"loud_sound", "🔊"},
    // Marks and signs
    {"white_check_mark", "✅"}, {"heavy_check_mark", "✔️"}, {"ballot_box_with_check", "☑️"},
    {"x", "❌"}, {"negative_squared_cross_mark", "❎"}, {"heavy_multiplication_x", "✖️"},
    {"heavy_plus_sign", "➕"}, {"heavy_minus_sign", "➖"}, {"heavy_division_sign", "➗"},
    {"question", "❓"}, {"grey_question", "❔"}, {"exclamation", "❗"}, {"heavy_exclamation_mark", "❗"},
    {"grey_exclamation", "❕"}, {"bangbang", "‼️"}, {"interrobang", "⁉️"}, {"warning", "⚠️"},
    {"no_entry", "⛔"}, {"no_entry_sign", "🚫"}, {"stop_sign", "🛑"}, {"information_source", "ℹ️"},
    {"recycle", "♻️"}, {"atom_symbol", "⚛️"}, {"infinity", "♾️"}, {"peace_symbol", "☮️"},
    {"yin_yang", "☯️"}, {"radioactive", "☢️"}, {"biohazard", "☣️"}, {"new", "🆕"}, {"free", "🆓"},
    {"up", "🆙"}, {"cool", "🆒"}, {"ok", "🆗"}, {"sos", "🆘"}, {"top", "🔝"}, {"soon", "🔜"},
    {"back", "🔙"}, {"end", "🔚"}, {"on", "🔛"}, {"red_circle", "🔴"}, {"orange_circle", "🟠"},
    {"yellow_circle", "🟡"}, {"green_circle", "🟢"}, {"large_blue_circle", "🔵"},
    {"blue_circle", "🔵"}, {"purple_circle", "🟣"}, {"black_circle", "⚫"}, {"white_circle", "⚪"},
    {"red_square", "🟥"}, {"orange_square", "🟧"}, {"yellow_square", "🟨"}, {"green_square", "🟩"},
    {"blue_square", "🟦"}, {"large_orange_diamond", "🔶"}, {"large_blue_diamond", "🔷"},
    {"small_orange_diamond", "🔸"}, {"small_blue_diamond", "🔹"}, {"arrow_right", "➡️"},
    {"arrow_left", "⬅️"}, {"arrow_up", "⬆️"}, {"arrow_down", "⬇️"}, {"arrow_upper_right", "↗️"},
    {"arrow_lower_right", "↘️"}, {"arrow_heading_up", "⤴️"}, {"arrow_heading_down", "⤵️"},
    {"arrows_counterclockwise", "🔄"}, {"repeat", "🔁"}, {"arrow_forward", "▶️"},
    {"arrow_backward", "◀️"}, {"fast_forward", "⏩"}, {"rewind", "⏪"}, {"pause_button", "⏸️"},
    {"stop_button", "⏹️"}, {"record_button", "⏺️"}, {"play_or_pause_button", "⏯️"},
    {"heavy_dollar_sign", "💲"}, {"copyright", "©️"}, {"registered", "®️"}, {"tm", "™️"},
    {"hash", "#️⃣"}, {"zero", "0️⃣"}, {"one", "1️⃣"}, {"two", "2️⃣"}, {"three", "3️⃣"},
    {"four", "4️⃣"}, {"five", "5️⃣"}, {"six", "6️⃣"}, {"seven", "7️⃣"}, {"eight", "8️⃣"},
    {"nine", "9️⃣"}, {"keycap_ten", "🔟"},
};

bool NameCharacter(char ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '+' || ch == '-';
}

} // namespace

std::string_view Emoji(std::string_view name)
{
    static const auto lookup = [] {
        std::unordered_map<std::string_view, std::string_view> map;
        for (const auto& entry : Table) {
            map.emplace(entry.name, entry.emoji);
        }
        return map;
    }();
    const auto found = lookup.find(name);
    return found == lookup.end() ? std::string_view{} : found->second;
}

std::string ReplaceEmoji(std::string_view text)
{
    std::string result;
    std::size_t copied = 0;
    for (auto open = text.find(':'); open != std::string_view::npos;) {
        std::size_t close = open + 1;
        while (close < text.size() && close - open <= 40 && NameCharacter(text[close])) {
            ++close;
        }
        if (close >= text.size() || text[close] != ':') {
            open = text.find(':', close);
            continue;
        }
        const auto emoji = close > open + 1 ? Emoji(text.substr(open + 1, close - open - 1)) : std::string_view{};
        if (emoji.empty()) {
            // The closing colon may open the next shortcode: "a:b:smile:".
            open = close;
            continue;
        }
        result.append(text.substr(copied, open - copied));
        result.append(emoji);
        copied = close + 1;
        open = text.find(':', copied);
    }
    if (copied == 0) {
        return std::string(text);
    }
    result.append(text.substr(copied));
    return result;
}

} // namespace xmdv::core

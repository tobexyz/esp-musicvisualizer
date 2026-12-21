// The web page of the visualizer is put together from the parts of the kit, the device layer and its own: the script reaches for elements by id, and every id it reaches for
// has to be in the markup (a card that moved to a library must not leave the script with nothing to hold on to).
#include <set>

#include "check.h"
#include "viz_page.h"

namespace {

std::set<std::string> idsUsedByTheScript(const std::string& page) {
    std::set<std::string> ids;
    size_t from = page.find("<script>");
    for (size_t i = from; (i = page.find("$('", i)) != std::string::npos;) {
        size_t end = page.find("')", i + 3);
        if (end == std::string::npos) break;
        std::string id = page.substr(i + 3, end - i - 3);
        bool plain = !id.empty();
        for (char c : id) plain = plain && (isalnum((unsigned char)c) || c == '_');
        if (plain) ids.insert(id);
        i = end;
    }
    return ids;
}

}  // namespace

TEST(page_every_id_the_script_uses_is_in_the_markup) {
    std::string page = kit::assemblePage(kVizPage);
    std::set<std::string> ids = idsUsedByTheScript(page);
    printf("  ids used: %zu\n", ids.size());
    CHECK(ids.size() > 20);
    for (const std::string& id : ids) {
        bool there = page.find("id=\"" + id + "\"") != std::string::npos;
        if (!there) printf("  no element with the id %s\n", id.c_str());
        CHECK(there);
    }
}

TEST(page_has_the_tabs_of_the_visualizer_and_the_shared_ones_and_the_pairing_card) {
    std::string page = kit::assemblePage(kVizPage);
    CHECK(page.find("data-t=\"strip\"") != std::string::npos);
    CHECK(page.find("data-t=\"wifi\"") != std::string::npos);  // from the kit
    CHECK(page.find("data-t=\"system\"") != std::string::npos);
    CHECK(page.find("id=\"pairCard\"") != std::string::npos);  // from the device layer
    CHECK(page.find("id=\"reboot\"") != std::string::npos);    // the Maintenance card of the kit
    CHECK(page.find("id=\"ledCount\"") != std::string::npos);
    CHECK(page.find("<title>Music Visualizer</title>") != std::string::npos);
}

TEST(page_script_of_the_product_comes_after_the_common_one_and_the_cards) {
    std::string page = kit::assemblePage(kVizPage);
    size_t common = page.find("async function jget(");
    size_t card = page.find("async function loadPairing");
    size_t own = page.find("let S={},timer=null,pend={};");
    CHECK(common != std::string::npos && card != std::string::npos && own != std::string::npos);
    CHECK(common < own && card < own);
}

#include "Nymera\nymera.h"

// Declarations
Page page_tags();
Page page_edit(Str id = "", Str title = "", Str description = "", Strs tags = {}, Strs links = {});

float center(float size){ return (1.0f - size) / 2.0f; }

struct Node {
    Str id, title, description; // id = version_index
    Strs tags, links;
};

int version = 1;
int nodeIndex = 0;
vector<Node> nodes;

void AddNode(Str id, Str title, Str description, Strs tags, Strs links){
    nodes.push_back({ id, title, description, tags, links });
}

// Declarations
Page page_tags();
Page page_edit(Str id = "", Str title = "", Str description = "", Strs tags = {}, Strs links = {});

float center(float size){ return (1.0f - size) / 2.0f; }

struct Node {
    Str id, title, description; // id = version_index
    Strs tags, links;
};

int version = 1;
int nodeIndex = 0;
vector<Node> nodes;

void AddNode(Str id, Str title, Str description, Strs tags, Strs links){
    nodes.push_back({ id, title, description, tags, links });
}

void DeleteNode(Str id) {
    auto it = std::find_if(nodes.begin(), nodes.end(),
        [&id](const Node& node) {
            return node.id == id;
        });

    if (it != nodes.end()) {
        nodes.erase(it);
    }
}

Page page_tags(){
    Page tags;
    tags.push_back({ Item::Type::Text,   "Tags",    center(0.1f), 0.03f, 0.30f, 0.05f, nullptr });
    tags.push_back({ Item::Type::Button, "Add", center(0.2f), 0.10f, 0.15f, 0.05f,
            [] { platform_switch_page(page_edit()); } });
    return tags;
}

Strs SplitString(Str text) {
    Strs result;
    stringstream ss(text);
    Str item;

    while (getline(ss, item, ',')) {
        if (!item.empty()) {
            result.push_back(item);
        }
    }

    return result;
}

Page page_edit(Str id, Str title, Str description, Strs tags, Strs links) {
    Page edit;

    edit.push_back({ Item::Type::Text,   "Edit",    center(0.1f), 0.03f, 0.30f, 0.05f, nullptr });
    edit.push_back({ Item::Type::Button, "Tags", center(0.2f), 0.10f, 0.15f, 0.05f,
            [] { platform_switch_page(page_tags()); } });

    edit.push_back({ Item::Type::Input, "", 0.1f, 0.10f, 0.8f, 0.05f, nullptr }); // 10 = Title
    edit.push_back({ Item::Type::Input, "", 0.1f, 0.20f, 0.8f, 0.05f, nullptr }); // 11 = Desc
    edit.push_back({ Item::Type::Input, "", 0.1f, 0.30f, 0.8f, 0.05f, nullptr }); // 12 = Tags
    edit.push_back({ Item::Type::InputBox, "", 0.1f, 0.40f, 0.8f, 0.30f, nullptr }); // 13 = Links

    edit.push_back({ Item::Type::Button, "Save", 0.1f, 0.75f, 0.2f, 0.05f, [id] {

        string title = platform_get_text(10);
        string desc  = platform_get_text(11);
        string tags  = platform_get_text(12);
        string links = platform_get_text(13);

        if (!id.empty()) {
            DeleteNode(id);
        }

        AddNode(
            to_string(version) + "_" + to_string(nodeIndex++),
            title,
            desc,
            SplitString(tags),
            SplitString(links)
        );

        platform_clear_text(0);
        platform_clear_text(1);
        platform_clear_text(2);
        platform_clear_text(3);

    } });

    return edit;
}

int main(){
    if (!platform_create_window(1200, 720, "NXA")) return 1;

    platform_switch_page(page_tags());

    while (platform_is_running()) {
        platform_update_window();
    }

    return 0;
}


// src/skills/dep_graph.cpp — YOU IMPLEMENT. Spec §6.2.
#include <unordered_set>
#include "skills/dep_graph.h"

#include <algorithm>
bool DepGraph::add_node(const std::string& found) {
    //see if it can find it
    if (requires_.find(found)!=requires_.end() ) {

        return false;


    }

    //this node has no requirements and is empty
    requires_[found] = {};

    return true;
}

bool DepGraph::add_edge(const std::string& back,const std::string& front) {




    auto lookingAt = requires_.find(back);

    //see if the first nide is there
    if (lookingAt == requires_.end()) {

        return false; //return false if so


    }

    //see if tehre is more than one edge
    for (const auto& requirement : lookingAt->second) {


        if (requirement ==front) {

            return false; //return false if so
        }
        else {
        }


    }

    //add connections to the front and back
    lookingAt->second.push_back(front);


    required_by_[front].push_back(back);

    return true;



}

bool DepGraph::has_node(const std::string& name) const {



    //this sees if the node is already existing
    if (requires_.find(name)!= requires_.end()) {


        return true;

    }
    else {
        return false;
    }

}

std::size_t DepGraph::node_count() const noexcept {

    return requires_.size();
}

const std::vector<std::string>& DepGraph::requirements(const std::string& name) const {
auto theOne = requires_.find(name);

    static const std::vector<std::string> kNone;

    

    // Return an empty vector if the node does not exist
    if (theOne== requires_.end()) {

    return kNone;
    }

    return theOne->second;
}

bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out,
                          std::string* error) const {
    // TODO: DFS with three colors (white / gray = on the current path /
    // black = finished). Spec §6.2 gives the exact error strings, and
    // Appendix D traces the diamond.
    // Clues:
    //  * Keep a vector<string> path of the gray nodes: push_back when a node
    //    turns gray, pop_back when it turns black. When an edge reaches a
    //    gray node x, the cycle is the part of path from x to the end, then
    //    x again. Check yourself with a>b, a>c, c>a: the answer is
    //    "cycle: a -> c -> a" (b is already finished and must not appear).
    //  * Append a node to *out when it turns BLACK (after its requirements),
    //    never when it turns gray.
    //  * Order of checks for each edge: missing node, then gray (cycle),
    //    then white (visit). Black: skip, that is not a cycle.
    //  * Separators are exactly " -> " (space, dash, greater-than, space).
    (void)root;
    (void)out;
    *error = "not implemented";
    return false;
}

std::vector<std::string> DepGraph::dependents(const std::string& name) const {
    // TODO: BFS over the reversed edges.
    // Clues:
    //  * Mark `name` itself as seen before you start, so a cycle can't add
    //    it to the result.
    //  * The order is by (distance, name). Easiest: sort each BFS level
    //    alphabetically before appending it. Sorting the whole result by
    //    name alone loses the nearest-first order.
    //  * std::queue<std::pair<std::string, int>> (node, distance) works, or
    //    process one level (a vector) at a time.
    (void)name;
    return {};
}

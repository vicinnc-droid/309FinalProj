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

bool DepGraph::dfs(const std::string& node,std::unordered_map<std::string, int>& color, std::vector<std::string>& path, std::vector<std::string>* out,std::string* error) const {




    //node is now gray
    color[node] = 1;


    path.push_back(node);

    for (const auto& req : requirements(node)) {

        //checks for missign reqirements
        if (!has_node(req) ) {

            *error = "this is missing"+req+" (sateted by -  " +node+" )";


            return false;
        }

        //checking for the cycle
        if (color[req]==1) {
            *error = "error:";

            auto theOne = std::find(path.begin(), path.end(), req);

            while (theOne != path.end()) {



                *error = *error+*theOne+" -> ";

                theOne = theOne+1;
            }

            *error = *error + req;


            return false;
        }


        //visit every node that has not previosuly been visited
        if (color[req] == 0) {


             if (!dfs(req, color, path, out, error)) {


                return false;

            }


        }


    }

    // Mark the node as finished
    color[node] = 2;
    path.pop_back();

    // Add the node after all its requirements
    out->push_back(node);

    return true;
}

bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out, std::string* error) const {

   
    if (!has_node(root)) { //idenify beggining node

        *error = "not found - "+root;


        return false;
    }

    
out->clear(); //make results empty
std::unordered_map<std::string, int>color;
std::vector<std::string> path;
    return dfs(root, color, path,out, error);
    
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

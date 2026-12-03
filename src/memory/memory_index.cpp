// src/memory/memory_index.cpp — YOU IMPLEMENT. Spec §4.3.

#include "memory/memory_index.h"
#include <utility>

MemoryIndex::~MemoryIndex() {
    // TODO: free every node (post-order: both children before the node).
    (void)root_;
}
//id is smaller, move it to the left, if it is bigger, right.
bool MemoryIndex::insert(MemoryRecord rec) {
    Node** theOne = &root_;

    while (*theOne != nullptr) {



        //checking ids
        if (rec.id<(*theOne)->rec.id) {


            theOne = &((*theOne )->left);
        }
        else if (rec.id>(*theOne)->rec.id) {


            theOne=&((*theOne)->right);
        }
        else {

            //returns false if the Id already exists
           return false;

        }
    }

    *theOne =  new Node{std::move(rec), nullptr, nullptr};

    count_+ = count_+1;

    return true;
}
//smaller ids->left, bigger -> right. 
//cases for mathcing ones as well.
const MemoryRecord* MemoryIndex::find(std::uint64_t id) const {

    const Node* theOne = root_;
    while (theOne != nullptr) {


        if (id <theOne->rec.id) {

            theOne =theOne->left;


        }
        else if (id > theOne->rec.id) {

            theOne=theOne->right;

        }
        else {

            return &theOne->rec;

        }
    }
    return nullptr;



}

//removes a node
MemoryIndex::Node* MemoryIndex::remove_node(Node* n, std::uint64_t id, bool* removed) {



    if (n == nullptr) {


        return nullptr;

    }

    if (id < n->rec.id) {

        n->l = remove_node(n->l, id, removed);
    }
    else if (id > n->rec.id) {

        n->r = remove_node(n->r, id, removed);
    }
    else {


        *removed = true;
        //if ther are 1 or 2 child nodes
        if (n->l ==nullptr) {

            Node* onHold = n->r;//onHold is the temperary value
            delete n;

            return onHold;
        }

        if (n->r == nullptr) {
            Node* onHold = n->l;


            delete n;
            return onHold;

        }

        //when there are 2 child nodes
         Node* aft = n->r;//aft is the successor
        while (aft->l != nullptr) {


            aft = aft->l;
        }

        n->rec = aft->rec;

        n->r = remove_node(n->r, aft->rec.id,removed);
    }


    return n;



}

bool MemoryIndex::remove(std::uint64_t id) {



    bool returnVal =false;

    root_ = remove_node(root_, id, &returnVal);

     if (returnVal) {

         count_ = count_-1;
     }


    return returnVal;

}

std::size_t MemoryIndex::size() const noexcept { return count_; }

std::size_t MemoryIndex::whatIsHeight(const Node* n) {



    if (n == nullptr) {

        return 0;
    }

std::size_t r = whatIsHeight(n->r);

    std::size_t l = whatIsHeight(n->l);
    

    return 1+(l > r ? l : r);
}

std::size_t MemoryIndex::height() const {


     return whatIsHeight(root_);

}

void MemoryIndex::for_each_in_order(const std::function<void(const MemoryRecord&)>& fn) const {
    // TODO: left subtree, then fn(node->rec), then right subtree.
    (void)fn;
}

void MemoryIndex::clear() {
    // TODO
    // Clue: after freeing the nodes, set root_ = nullptr and count_ = 0, or
    // the destructor frees them a second time.
}

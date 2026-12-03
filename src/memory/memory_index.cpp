// src/memory/memory_index.cpp — YOU IMPLEMENT. Spec §4.3.

#include "memory/memory_index.h"
#include <utility>

MemoryIndex::~MemoryIndex() {

    clear();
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

    count_ = count_+1;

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

        n->left = remove_node(n->left, id, removed);
    }
    else if (id > n->rec.id) {

        n->right = remove_node(n->right, id, removed);
    }
    else {


        *removed = true;
        //if ther are 1 or 2 child nodes
        if (n->left ==nullptr) {

            Node* onHold = n->right;//onHold is the temperary value
            delete n;

            return onHold;
        }

        if (n->right == nullptr) {
            Node* onHold = n->left;


            delete n;
            return onHold;

        }

        //when there are 2 child nodes
         Node* aft = n->right;//aft is the successor
        while (aft->left!= nullptr) {


            aft = aft->left;
        }

        n->rec = aft->rec;

        n->right = remove_node(n->right, aft->rec.id,removed);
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

std::size_t r = whatIsHeight(n->right);

    std::size_t l = whatIsHeight(n->left);
    

    return 1+(l > r ? l : r);
}

std::size_t MemoryIndex::height() const {


     return whatIsHeight(root_);

}

void MemoryIndex::make_order(const Node* n, const std::function<void(const MemoryRecord&)>& fn) {

    if (n == nullptr) {


        return;
    }


   make_order(n->left, fn);


fn(n->rec);
    make_order(n->right, fn);

}

void MemoryIndex::for_each_in_order(

    const std::function<void(const MemoryRecord&)>& fn) const {

    make_order(root_,fn);


}

//rids the node
void MemoryIndex::rid(Node* n) {
    if (n == nullptr) {
        return;
    }

rid(n->right);//rid left child
    rid(n->left);//rid right child

    

    delete n;

}


//deletes every node in the tree
void MemoryIndex::clear() {


    rid(root_);

    //makes tree empty
   count_ = 0;
    root_ = nullptr;

    
}

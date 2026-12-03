// include/util/lru_cache.h
//
// YOU IMPLEMENT (this whole file; it is a template). Spec §4.2.
//
// A fixed-capacity cache that evicts the Least Recently Used entry.
// Both get() and put() must be O(1) (expected), so it is built from two
// structures that point at the same nodes:
//
//   std::unordered_map<Key, Node*>   finds a key's node in O(1)
//   a doubly linked list of Nodes    keeps recency order:
//        head_ = most recently used ... tail_ = least recently used
//s

#pragma once
#include <cstddef>
#include <functional>
#include <unordered_map>
#include <utility>
#include <vector>

template <typename Key, typename Value, typename Hash = std::hash<Key>>
class LruCache {
public:
    struct Stats {
        std::size_t hits = 0;        // get() found the key
        std::size_t misses = 0;      // get() did not find the key
        std::size_t evictions = 0;   // put() removed the LRU entry to make room
    };

    // A cache holding at most `capacity` entries. Capacity 0 is legal: such a
    // cache never stores anything (every get() is a miss).
    explicit LruCache(std::size_t capacity) : capacity_(capacity) {}

    // Frees every node.
    ~LruCache() { clear(); }

    // Copying a cache of raw-pointer nodes is not needed; forbid it.
    LruCache(const LruCache&) = delete;
    LruCache& operator=(const LruCache&) = delete;

    // Hit: marks the entry most recently used, counts a hit, and returns a
    //      pointer to its value (valid until the next put/erase/clear).
    // Miss: counts a miss and returns nullptr.
    const Value* get(const Key& key) {

    //find the key in hash
    auto it = map_.find(key);
    if (it ==map_.end()) { //if not found

        stats_.misses = stats_.misses+ 1;


        return nullptr;


    }

    //cache hit
    stats_.hits = stats_.hits +1;



    Node* n = it->second;
    move_to_front(n);

    
    return &n->value;
}

    // Key present: replaces its value and marks it most recently used (no
    //   eviction, no hit/miss counted).
    // Key absent: if the cache is full, evicts the least recently used entry
    //   (counting one eviction), then inserts the new entry as most recently
    //   used. With capacity 0, does nothing.
    void put(const Key& key, Value value) {

    //forwhen capacity is 0, do nothing
    if (capacity_ == 0) {

        return;


    }

    // make sure jey is not used alr
    auto kFind =map_.find(key);
    if (kFind != map_.end()) {
        Node* n = kFind->second;


        n->value = std::move(value);

        
       move_to_front(n);

        return;


    }

    //for when cache i sfull
    if (map_.size()== capacity_) {
        Node* veve = tail_;
        unlink(veve); //unlink node

        //key removal line
        map_.erase(veve->key);
        delete veve;
        stats_.evictions = stats_.evictions+1;
    }
   Node* n = new Node{key, std::move(value), nullptr, nullptr};
    map_[key] = n;
    push_front(n);


}

    // True if the key is cached. Does NOT change recency or stats.
    bool contains(const Key& key) const {


       return map_.find(key)!=map_.end();
        
        (void)key;

        return false;
    }

    // Removes the key if present (not an eviction). Returns whether it was.
    bool erase(const Key& key) {


    //search hash for the specified key
    auto it = map_.find(key);
    // look if the key already has been used
    if (it== map_.end()) {

        return false;


    }




    Node* n = it->second;

    //unlink node
    unlink(n);
    map_.erase(it); //remove from hash
    delete n;


    return true;


}

    // Removes every entry. Stats are kept.
    void clear() {
    Node* n = head_;

    
    while (n != nullptr) {

        Node* next = n->next;
        delete n;
       n = next;

    
    }

    //clear the hash map
    map_.clear();



    tail_ = nullptr;
    //reset the pointers for the head and tail
    head_ = nullptr;
    
}

    std::size_t size() const noexcept { return map_.size(); }
    std::size_t capacity() const noexcept { return capacity_; }
    Stats       stats() const noexcept { return stats_; }

    // Keys from most to least recently used, by walking the list from head_.
    // Used by the tests to check your recency order.
    std::vector<Key> keys_mru_to_lru() const {
        std::vector<Key> out;
        for (Node* n = head_; n != nullptr; n = n->next) out.push_back(n->key);
        return out;
    }

private:
    struct Node {
        Key   key;
        Value value;
        Node* prev;
        Node* next;
    };

    // ===== YOUR HELPERS AND MEMBERS =====
    // Suggested helpers: unlink(Node*), push_front(Node*), move_to_front(Node*).
    // Clue for unlink(n): four cases. If n has a prev, prev->next skips n,
    // otherwise n was head_ and head_ moves to n->next. Likewise, if n has
    // a next, next->prev skips n, otherwise n was tail_ and tail_ moves to
    // n->prev. Unlinking the only node leaves head_ == tail_ == nullptr.
    // Spec Appendix B lists every pointer write.

    //unlink specified node
void unlink(Node* n) {

    //add the next node

    if (n->prev!= nullptr) {


        n->prev->next = n->next;
    }
    else {


        //special case when there is no previouus node
        head_ = n->next;
    }

    //next noe is not pointing to previous node
    if (n->next!= nullptr) {


        n->next->prev = n->prev;
    }
    else {
        tail_ = n->prev;

    }
   n->next = nullptr;

    n->prev = nullptr;

    
}

//add a node to the front
void push_front(Node* n) {

    //head node
    n->prev = nullptr;

    n->next =head_;

    if (head_ != nullptr) {
        //changing previoud
       head_->prev = n;
    }
    else { //when non existent
        tail_ = n;

    }
    head_ = n;


}
//node is now at the front
void move_to_front(Node* n) {
    if (n ==head_) {


        return;

    }

    //unink the node
    unlink(n);
    push_front(n); // then insert
}

    std::unordered_map<Key, Node*, Hash> map_;
    Node*       head_ = nullptr;
    Node*       tail_ = nullptr;
    std::size_t capacity_;
    Stats       stats_;
};

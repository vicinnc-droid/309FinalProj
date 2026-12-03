// src/skills/skill_index.cpp — YOU IMPLEMENT. Spec §6.3.

#include "skills/skill_index.h"
#include "util/min_heap.h"
#include "util/text.h"

void SkillIndex::add(std::size_t doc_id, std::string_view text) {



    for (const auto& word : unique_tokens(text) ) {


    //stores the ID
    postings_[word].push_back(doc_id);

    }
}

const std::vector<std::size_t>* SkillIndex::postings(std::string_view word) const {




    auto theOne = postings_.find(std::string(word));

    
    if (theOne == postings_.end()) {


        return nullptr; //word was not idntified

    }




    //return pointer
    return &theOne->second;

}

std::size_t SkillIndex::word_count() const noexcept {

    return postings_.size();


}

std::vector<std::size_t> SkillIndex::search(std::string_view query, std::size_t k) const {
    std::unordered_map<std::size_t, std::size_t> overall;
    for (const auto& lookingAt : unique_tokens(query)) {



        const auto* every = postings(lookingAt);

        if (every != nullptr) {



            for (std::size_t id : *every) {

                overall[id]++;


            }
        }
    }

    //save the other IDs
    std::vector<std::pair<std::size_t, std::size_t>> other;

    for (const auto& entry : overall) {


        other.push_back({entry.second, entry.first});

    }

    //look at documents and compare ids
    auto decide = [](const auto& a, const auto& b) {
        
        if (a.first != b.first) {

            return a.first < b.first;


        }

        return a.second > b.second;
    };

    //locate k documents
    auto best = top_k(other, k, decide);



    std::vector<std::size_t> returnVal;

    //psuh back
    for (const auto& entry : best) {


        returnVal.push_back(entry.second);

    }

    return returnVal;

    
}

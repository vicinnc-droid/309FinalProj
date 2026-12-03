// src/memory/context_builder.cpp — YOU IMPLEMENT. Spec §4.4.

#include "memory/context_builder.h"
#include "util/min_heap.h"

ContextPlan select_context(const std::vector<ContextItem>& items, std::size_t budget, std::size_t keep_recent) {



    ContextPlan method{};

    std::vector<bool> keep(items.size(), true);
    //add up the tokens
    for (const auto& item : items) {

        method.total_tokens =method.total_tokens+item.tokens;


    }

    //recent messages placement
    std::size_t rMessages = 0;
    if (keep_recent < items.size()) {


        rMessages = items.size()-keep_recent;

    }

    MinHeap<std::pair<int, std::size_t>> heap;

    if (method.total_tokens > budget) {

        //add the mssages onto the heap
        for (std::size_t i=0; i< items.size(); i++) {
            if (items[i].pinned || i >= rMessages|| items[i].role == Role::System) {

             continue;


            }
            heap.push({drop_rank(items[i].role), i});

        }

         //message removal
        while (method.total_tokens >budget && !heap.empty()) {
            auto one = heap.pop();

            std::size_t index = one.second;

            keep[index] = false;


            method.total_tokens = method.total_tokens-items[index].tokens;
            
        }





    }

    //gether messages that are left
    for (std::size_t num = 0; num < items.size(); num++) {

        if (keep[num]) {

            method.keep.push_back(num);
            
        }
    }

    method.over_budget = method.total_tokens > budget;

    return method;
}
